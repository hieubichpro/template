#include "download.h"

std::string win_base64_encode1(const std::string& in) {
    std::string out;
    const std::string b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int val = 0, valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(b64[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(b64[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

ULONG rand_ulong(void) {
    static unsigned long state = 88172645463325252UL; // Seed khởi tạo
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

Downloader::Downloader( ULONG chunk_size ) : chunkSize(chunk_size) {}

BOOL Downloader::IsTasks()
{
	if (this->downloads.size()) {
		for (int i = 0; i < this->downloads.size(); i++) {
			if (this->downloads[i].state == DOWNLOAD_STATE_RUNNING)
				return true;
		}
	}
	return false;
}

DownloadData Downloader::CreateDownloadData(string taskId, HANDLE hFile, ULONG64 size)
{
	DownloadData downloadData;
	downloadData.taskId   = taskId;
	downloadData.fileId   = rand_ulong();
	downloadData.hFile    = hFile;
	downloadData.fileSize = size;
	downloadData.index    = 0;
	downloadData.state    = DOWNLOAD_STATE_RUNNING;

	this->downloads.push_back(downloadData);
    // cout << "DownloadData created: taskId=" << downloadData.taskId << ", fileId=" << downloadData.fileId << ", fileSize=" << downloadData.fileSize << endl;
    cout << "DownloadData created: taskId=" << downloadData.taskId << ", fileId=" << downloadData.fileId << ", fileSize=" << downloadData.fileSize << endl;
    return downloadData;
}

void Downloader::ProcessDownloader(json *result)
{
	if ( !this->downloads.size() )
		return;
	
	for (int i = 0; i < downloads.size(); i++) {
		if (downloads[i].state == DOWNLOAD_STATE_RUNNING) {
            // cout << "YOLO, im in loop for download proceses" << endl;
			LPVOID buffer = (LPVOID)malloc(this->chunkSize);
			ULONG readedBytes = 0;
			ReadFile(downloads[i].hFile, buffer, this->chunkSize, &readedBytes, NULL);
			if (readedBytes > 0) {
				downloads[i].index += readedBytes;

                json sub_result;

                sub_result["command"] = "download";
                sub_result["file_id"] = downloads[i].fileId;
                sub_result["status"] = DOWNLOAD_CONTINUE;
                sub_result["file_data"] = win_base64_encode1(std::string((char*)buffer, readedBytes));

                json task_data;
                task_data["task_id"] = downloads[i].taskId;
                task_data["output"]  = sub_result.dump();

                result->push_back(task_data); 
                // cout << "RESULT COMMAND: " << result.dump() << endl;
                // return result;
				// packer->Pack32(downloads[i].taskId);
				// packer->Pack32(COMMAND_DOWNLOAD);
				// packer->Pack32(downloads[i].fileId);
				// packer->Pack8(DOWNLOAD_CONTINUE);
				// packer->PackBytes( (BYTE*) buffer, readedBytes);

				if (downloads[i].fileSize == downloads[i].index)
					downloads[i].state = DOWNLOAD_STATE_FINISHED;
			}
			else {
				downloads[i].state = DOWNLOAD_STATE_CANCELED;

				// packer->Pack32(downloads[i].taskId);
				// packer->Pack32(COMMAND_DOWNLOAD_STATE);
				// packer->Pack32(downloads[i].fileId);
				// packer->Pack8(downloads[i].state);
			}
			if(buffer)
				free(buffer);
		}

		if ( downloads[i].state == DOWNLOAD_STATE_FINISHED ) {
            json sub_result;

            sub_result["command"] = "download";
            sub_result["file_id"] = downloads[i].fileId;
            sub_result["status"] = DOWNLOAD_FINISH;
            // sub_result["file_data"] = win_base64_encode(std::string((char*)buffer, readedBytes));

            json task_data;
            task_data["task_id"] = downloads[i].taskId;
            task_data["output"]  = sub_result.dump();

            result->push_back(task_data); 
			// packer->Pack32(downloads[i].taskId);
			// packer->Pack32(COMMAND_DOWNLOAD);
			// packer->Pack32(downloads[i].fileId);
			// packer->Pack8(DOWNLOAD_FINISH);
	    }

		if ( downloads[i].state == DOWNLOAD_STATE_CANCELED || downloads[i].state == DOWNLOAD_STATE_FINISHED ) {
			if (downloads[i].hFile) {
				CloseHandle(downloads[i].hFile);
				downloads[i].hFile = NULL;
			}

			downloads.erase(downloads.begin() + i);
			--i;
		}
	}
}