package main

import (
	"adaptix_listener_hieu_http/openmalleable"
	"context"
	"crypto/aes"
	"crypto/cipher"
	// "crypto/rc4"
	"encoding/base64"
	// "encoding/binary"
	// "encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	// "math/rand"
	"net/http"
	"os"
	"strings"
	// "sync"
	"time"

	"github.com/gin-gonic/gin"
)

// HTTPConfig holds configuration for the HTTP listener.
// These values come from the UI form defined in ax_config.axs.
type HTTPConfig struct {
	HostBind         string `json:"host_bind"`
	PortBind         int    `json:"port_bind"`
	CallbackAddress  string `json:"callback_address"`
	ApiPath          string `json:"api_path"`
	MalleableProfile string `json:"malleable_profile"`
	EncryptKey       string `json:"encrypt_key"`
}

const (
	colorBlue  = "\033[34m"
	colorRed   = "\033[31m"
	colorReset = "\033[0m"
)

// var (
// 	malleableServer  *openmalleable.MalleableServer
// 	currentChallenge string
// 	challengeMu      sync.Mutex
// 	randomSource     = rand.New(rand.NewSource(time.Now().UnixNano()))
// 	randomMu         sync.Mutex
// )

// HTTP represents an HTTP listener instance.
// Manages the Gin web server and handles agent communication.
type HTTP struct {
	GinEngine *gin.Engine
	Server    *http.Server
	Config    HTTPConfig
	Name      string
	Active    bool

	MProfile *openmalleable.MalleableProfile
	MServer  *openmalleable.MalleableServer
}

// AgentRequest represents the JSON structure sent by agents.
// Beat: 18-char string (8-char watermark + 10-char agent ID)
// Init: System information sent only on first check-in
// Results: Array of task execution results from previous beacon
type AgentRequest struct {
	Beat    string                   `json:"beat"`
	Init    map[string]interface{}   `json:"init,omitempty"`
	Results []map[string]interface{} `json:"results,omitempty"`
}

func (handler *HTTP) InitProfile() error {
	handler.MProfile = openmalleable.NewMalleableProfile(handler.Config.MalleableProfile)
	handler.MServer = openmalleable.NewMalleableServer(handler.MProfile)

	return nil
}

func (handler *HTTP) Start(ts Teamserver) error {
	gin.SetMode(gin.ReleaseMode)
	router := gin.New()

	router.NoRoute(func(c *gin.Context) {
		handler.processRequest(c)
	})
	handler.Active = true
	handler.Server = &http.Server{
		Addr:    fmt.Sprintf("%s:%d", handler.Config.HostBind, handler.Config.PortBind),
		Handler: router,
	}

	fmt.Printf("[Lamperl_Listener] Started listener: http://%s:%d%s\n",
		handler.Config.HostBind, handler.Config.PortBind, handler.Config.ApiPath)

	go func() {
		err := handler.Server.ListenAndServe()
		if err != nil && !errors.Is(err, http.ErrServerClosed) {
			fmt.Printf("Error starting HTTP server: %v\n", err)
			return
		}
	}()

	time.Sleep(500 * time.Millisecond)
	return nil
}

func (handler *HTTP) Stop() error {
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Second)
	defer cancel()
	return handler.Server.Shutdown(ctx)
}

func (handler *HTTP) processRequest(ctx *gin.Context) {

	// Get agent's IP
	externalIP := strings.Split(ctx.Request.RemoteAddr, ":")[0]
	// Log request received with method/path/remote address
	fmt.Printf("[DEBUG] Host:%s | Request received: %s %s from %s\n", ctx.Request.Host, ctx.Request.Method, ctx.Request.URL.Path, externalIP)

	// Read body
	body, err := io.ReadAll(ctx.Request.Body)
	if err != nil {
		fmt.Printf("[DEBUG] Failed to read request body: %v\n", err)
		return
	}

	// Build openmalleable request from Gin context
	httpRequest := openmalleable.NewHTTPRequestFromHTTP(ctx.Request, body)
	logColored("[DEBUG] Raw HTTP request:\n"+formatRequestText(ctx.Request, httpRequest), colorBlue)

	// Try to handle as GET (check-in/task retrieval) first
	if ctx.Request.Method == "GET" {
		handler.tryHandleGet(ctx, httpRequest, externalIP)
		fmt.Println("Im in here twice")
		return
	}

	// Try to handle as POST (task result submission)
	if ctx.Request.Method == "POST" {
		handler.tryHandlePost(ctx, httpRequest, externalIP)
		fmt.Println("Can you see me")
		return
	}
}

func (handler *HTTP) tryHandleGet(ctx *gin.Context, httpRequest openmalleable.HttpRequest, externalIP string) bool {

	variant := "default"
	metadata, err := handler.MServer.ExtractMetadata(httpRequest, variant)

	if err != nil {
		fmt.Printf("[DEBUG] GET metadata extraction failed: %v\n", err)
		// t.pageError(ctx)
		return true
	}

	agentType, agentId, beat, err := handler.parseMetadataBeat(metadata)
	if err != nil {
		fmt.Printf("[DEBUG] Failed to parse metadata beat: %v\n", err)
		// t.pageError(ctx)
		return true
	}

	created := false
	if !Ts.TsAgentIsExists(agentId) {
		_, err = Ts.TsAgentCreate(agentType, agentId, beat, handler.Name, externalIP, true)
		if err != nil {
			fmt.Printf("[DEBUG] Failed to create new agent %s: %v\n", agentId, err)
			// t.pageError(ctx)
			return true
		}
		created = true
	}

	if created {
		fmt.Printf("[DEBUG] Successful new agent created: id=%s type=%s ip=%s\n", agentId, agentType, externalIP)
	} else {
		fmt.Printf("[DEBUG] Successful tick/update from agent %s (GET request matched)\n", agentId)
	}

	_ = Ts.TsAgentSetTick(agentId, handler.Name)

	responseData, err := Ts.TsAgentGetHostedAll(agentId, 0x1900000) // 25 Mb
	responseData_encoded := base64.StdEncoding.EncodeToString(responseData)
	if err != nil {
		fmt.Printf("[DEBUG] Failed to get hosted tasks for agent %s: %v\n", agentId, err)
		// t.pageError(ctx)
		return true
	}

	response, err := handler.MServer.BuildGetResponse([]byte(responseData_encoded), variant)
	if err != nil {
		fmt.Printf("[DEBUG] Failed to build malleable GET response: %v\n", err)
		// t.pageError(ctx)
		return true
	}
	// logColored("[DEBUG] Raw HTTP response:\n"+formatResponseText(response), colorRed)

	handler.sendMalleableResponse(ctx, response)
	return true
}

func (handler *HTTP) tryHandlePost(ctx *gin.Context, httpRequest openmalleable.HttpRequest, externalIP string) bool {
	// variant := handler.findPostVariant(httpRequest.Method, httpRequest.Path)
	// if variant == "" {
	// 	variant = "default"
	// 	// return false
	// }
	variant := "default"

	// sessionID, err := handler.MServer.ExtractSessionID(httpRequest, variant)
	// if err != nil {
	// 	fmt.Printf("[DEBUG] POST session ID extraction failed: %v\n", err)
	// 	// t.pageError(ctx)
	// 	return true
	// }

	outputData, err := handler.MServer.ExtractOutput(httpRequest, variant)
	if err != nil {
		fmt.Printf("[DEBUG] POST output extraction failed: %v\n", err)
		// t.pageError(ctx)
		return true
	}

	agentType, agentId, beat, err := handler.parseMetadataBeat(outputData)
	if err != nil {
		fmt.Printf("[DEBUG] Failed to parse session ID beat: %v\n", err)
		// t.pageError(ctx)
		return true
	}

	if !Ts.TsAgentIsExists(agentId) {
		_, err = Ts.TsAgentCreate(agentType, agentId, beat, handler.Name, externalIP, true)
		if err != nil {
			fmt.Printf("[DEBUG] Failed to create new agent %s from POST: %v\n", agentId, err)
			// t.pageError(ctx)
			return true
		}
		fmt.Printf("[DEBUG] Successful new agent created: id=%s type=%s ip=%s\n", agentId, agentType, externalIP)
	} else {
		fmt.Printf("[DEBUG] Successful tick/update from agent %s (POST request matched)\n", agentId)
	}

	_ = Ts.TsAgentSetTick(agentId, handler.Name)

	if err := Ts.TsAgentProcessData(agentId, beat); err != nil {
		fmt.Printf("[DEBUG] Failed to process agent output for %s: %v\n", agentId, err)
		// t.pageError(ctx)
		return true
	}

	response, err := handler.MServer.BuildPostResponse([]byte{}, variant)
	if err != nil {
		fmt.Printf("[DEBUG] Failed to build malleable POST response: %v\n", err)
		// t.pageError(ctx)
		return true
	}
	// logColored("[DEBUG] Raw HTTP response:\n"+formatResponseText(response), colorBlue)

	handler.sendMalleableResponse(ctx, response)
	return true
}

func (handler *HTTP) parseMetadataBeat(data []byte) (string, string, []byte, error) {
	if len(data) < 8 {
		return "", "", nil, errors.New("metadata too short")
	}

	data1, err := base64.StdEncoding.DecodeString(string(data))
	data1, err = RC4Crypt(data1, []byte(handler.Config.EncryptKey))
	// Parse JSON
	var req AgentRequest
	err = json.Unmarshal(data1, &req)
	if err != nil {
		return "", "", nil, fmt.Errorf("failed to parse JSON: %v", err)
	}

	if len(req.Beat) != 18 {
		return "", "", nil, fmt.Errorf("invalid beat format: expected 18 chars, got %d", len(req.Beat))
	}

	watermark := req.Beat[:8]
	agentIdHex := req.Beat[8:]

	var agentData []byte
	var beat []byte

	if req.Init != nil {
		beat, err = json.Marshal(req.Init)
		if err != nil {
			return "", "", nil, errors.New("failed to encode init data")
		}
		agentData = beat // Same data for initial checkin
	} else if req.Results != nil {
		fmt.Printf("[PARSE] Received %d results from agent\n", len(req.Results))
		// fmt.Printf("[PARSE] Results: %s\n", req.Results)
		// Regular beacon - encode results as JSON
		beat = []byte{} // Empty beat for regular checkins
		agentData, err = json.Marshal(req.Results)
		if err != nil {
			return "", "", nil, errors.New("failed to encode results")
		}
	} else {
		// Empty beacon
		beat = []byte{}
		agentData = []byte("[]")
	}

	return watermark, agentIdHex, agentData, nil
}

func (handler *HTTP) sendMalleableResponse(ctx *gin.Context, response openmalleable.HttpResponse) {
	for _, header := range response.HeaderList {
		ctx.Header(header.Key, header.Value)
	}

	statusCode := response.StatusCode
	if statusCode == 0 {
		statusCode = 200
	}

	if len(response.Body) > 0 {
		ctx.Data(statusCode, "", response.Body)
	} else {
		ctx.Status(statusCode)
	}
}

// func (handler *HTTP) parseRequest(ctx *gin.Context) (string, string, []byte, []byte, error) {
// 	// Read POST body
// 	enc_key := ctx.Request.Header.Get("Cookie")
// 	bodyData, err := io.ReadAll(ctx.Request.Body)
// 	if err != nil {
// 		return "", "", nil, nil, fmt.Errorf("failed to read request body: %v", err)
// 	}

// 	// fmt.Printf("[PARSE] Raw body (%d bytes): %s\n", len(bodyData), string(bodyData))
// 	bodyData, err = base64.StdEncoding.DecodeString(string(bodyData))
// 	// fmt.Printf("After Decode %s\n", bodyData)
// 	bodyData, err = RC4Crypt(bodyData, []byte(enc_key))
// 	// fmt.Printf("After RC4Crypt %s\n", bodyData)
// 	if err != nil {
// 		return "", "", nil, nil, fmt.Errorf("failed to decrypt body: %v", err)
// 	}

// 	// Parse JSON
// 	var req AgentRequest
// 	err = json.Unmarshal(bodyData, &req)
// 	if err != nil {
// 		return "", "", nil, nil, fmt.Errorf("failed to parse JSON: %v", err)
// 	}

// 	fmt.Printf("[PARSE] Beat from JSON: %s (len=%d)\n", req.Beat, len(req.Beat))

// 	// Parse beat: watermark (8 hex chars) + agent_id (10 hex chars) = 18 chars total
// 	if len(req.Beat) != 18 {
// 		return "", "", nil, nil, fmt.Errorf("invalid beat format: expected 18 chars, got %d", len(req.Beat))
// 	}

// 	watermark := req.Beat[:8]
// 	agentIdHex := req.Beat[8:]

// 	// The "beat" parameter is what gets passed to CreateAgent - it should be the init data for first checkin
// 	var beat []byte
// 	var agentData []byte

// 	if req.Init != nil {
// 		// Initial check-in - encode init data as JSON for both beat and agentData
// 		req.Init["enc_key"] = enc_key

// 		beat, err = json.Marshal(req.Init)
// 		if err != nil {
// 			return "", "", nil, nil, errors.New("failed to encode init data")
// 		}
// 		agentData = beat // Same data for initial checkin
// 	} else if req.Results != nil {
// 		fmt.Printf("[PARSE] Received %d results from agent\n", len(req.Results))
// 		// fmt.Printf("[PARSE] Results: %s\n", req.Results)
// 		// Regular beacon - encode results as JSON
// 		beat = []byte{} // Empty beat for regular checkins
// 		agentData, err = json.Marshal(req.Results)
// 		if err != nil {
// 			return "", "", nil, nil, errors.New("failed to encode results")
// 		}
// 	} else {
// 		// Empty beacon
// 		beat = []byte{}
// 		agentData = []byte("[]")
// 	}

// 	return watermark, agentIdHex, beat, agentData, nil
// }

func RC4Crypt(data []byte, key []byte) ([]byte, error) {
	paddedKey := make([]byte, 16)
	copy(paddedKey, key)

	block, err := aes.NewCipher(paddedKey)
	if err != nil {
		return nil, err
	}

	iv := make([]byte, aes.BlockSize)
	stream := cipher.NewCTR(block, iv)

	out := make([]byte, len(data))
	stream.XORKeyStream(out, data)

	return out, nil
}
func logLine(message string) {
	fmt.Println(message)
}

func logColored(message, color string) {
	if stdoutIsTerminal() {
		logLine(color + message + colorReset)
		return
	}
	logLine(message)
}

func stdoutIsTerminal() bool {
	info, err := os.Stdout.Stat()
	if err != nil {
		return false
	}
	return (info.Mode() & os.ModeCharDevice) != 0
}

func formatResponseText(response openmalleable.HttpResponse) string {
	reason := http.StatusText(response.StatusCode)
	statusLine := fmt.Sprintf("HTTP/1.1 %d", response.StatusCode)
	if reason != "" {
		statusLine += " " + reason
	}

	lines := []string{statusLine, fmt.Sprintf("Content-Length: %d", len(response.Body))}
	for _, header := range response.HeaderList {
		lines = append(lines, fmt.Sprintf("%s: %s", header.Key, header.Value))
	}
	lines = append(lines, "")
	if len(response.Body) > 0 {
		lines = append(lines, string(response.Body))
	}
	return strings.Join(lines, "\r\n")
}
func formatRequestText(r *http.Request, httpRequest openmalleable.HttpRequest) string {
	lines := []string{fmt.Sprintf("%s %s HTTP/1.1", httpRequest.Method, fullPath(r))}
	for key, values := range r.Header {
		for _, value := range values {
			lines = append(lines, fmt.Sprintf("%s: %s", key, value))
		}
	}
	if r.Host != "" {
		lines = append(lines, "Host: "+r.Host)
	}
	lines = append(lines, "")
	if len(httpRequest.Body) > 0 {
		lines = append(lines, string(httpRequest.Body))
	}
	return strings.Join(lines, "\r\n")
}
func fullPath(r *http.Request) string {
	if r.URL.RawQuery != "" {
		return r.URL.Path + "?" + r.URL.RawQuery
	}
	return r.URL.Path + "?"
}
