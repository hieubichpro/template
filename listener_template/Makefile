all: clean
	@ echo "    * Building listener_custom_http plugin"
	@ mkdir dist
	@ cp config.yaml ax_config.axs ./dist/
	@ GOEXPERIMENT=jsonv2,greenteagc go build -buildmode=plugin -ldflags="-s -w" -o ./dist/app.so pl_main.go pl_http.go 
	@ echo "      done..."

clean:
	@ rm -rf dist
