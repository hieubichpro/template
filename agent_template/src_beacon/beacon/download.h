#pragma once
#include <windows.h>
#include <vector>
#include <string>
#include <iostream>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;


#define COMMAND_DOWNLOAD  32
#define COMMAND_DOWNLOAD_STATE     35

#define DOWNLOAD_START    0x1
#define DOWNLOAD_CONTINUE 0x2
#define DOWNLOAD_FINISH   0x3

#define DOWNLOAD_STATE_RUNNING  0x1
#define DOWNLOAD_STATE_STOPPED  0x2
#define DOWNLOAD_STATE_FINISHED 0x3
#define DOWNLOAD_STATE_CANCELED 0x4

struct DownloadData {
	string   taskId;
	ULONG   fileId;
	HANDLE  hFile;
	ULONG64 fileSize;
	ULONG64 index;
	BYTE    state;
};

class Downloader
{
public:
	vector<DownloadData> downloads;
	ULONG chunkSize = 0;

	Downloader( ULONG chunk_size );

	DownloadData CreateDownloadData(string taskId, HANDLE hFile, ULONG64 size);
	void         ProcessDownloader(json* result);
	BOOL		 IsTasks();

};