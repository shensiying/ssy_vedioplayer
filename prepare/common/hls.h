#pragma once
extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
    #include <libavutil/opt.h>
    #include <libavutil/error.h>
}
#include <iostream>
#include <string>
#include <vector>
#include <memory>

namespace ssyhls {

    const std::string HLS_EXTM3U = "#EXTM3U";
    const std::string HLS_VERSION = "#EXT-X-VERSION:";
    const std::string HLS_TARGETDURATION = "#EXT-X-TARGETDURATION:";
    const std::string HLS_SEQUENCE = "EXT-X-MEDIA-SEQUENCE:";
    const std::string HLS_PLAYLIST_TYPE = "EXT-X-PLAYLIST-TYPE";
    const std::string HLS_INDEPENDENT_SEGMENTS = "#EXT-X-INDEPENDENT-SEGMENTS";
    const std::string HLS_ENDLIST = "#EXT-X-ENDLIST";
    const std::string HLS_EXTINF = "#EXTINF:";
    
    // 解析M3U8 播放列表文件
    // 提取播放列表中的元数据和切片信息，以便播放器能够正确地播放视频流
    class M3U8Info {
        public:
            using ptr = std::shared_ptr<M3U8Info>;
            using StrPair = std::pair<std::string, std::string>;

            M3U8Info(const std::string& filename);

            // 解析M3U8 播放列表文件
            bool parse();
            // 将解析好的M3U8 播放列表文件写入文件
            bool write();
            
            // 获取m3u8文件头信息
            std::vector<std::string>& headers();
            // 获取m3u8文件分片信息
            std::vector<StrPair>& pieces();
        private:
            std::string _filename;
            std::vector<std::string> _headers;
            std::vector<StrPair> _pieces;
    };

    struct hls_setttings {
        size_t hls_time;
        std::string playlist_type;
        std::string base_url;
    };
    
    // 将普通视频文件 根据 HLS 协议 转换为 M3U8 格式
    //原始视频文件 (如 video.mp4)
    //      ↓
    // [HLSTranscoder 转码]
    //     ↓
    // 生成多个文件：
    // ├── playlist.m3u8          ← M3U8 播放列表文件
    // ├── segment0.ts             ← 视频切片 1
    // ├── segment1.ts             ← 视频切片 2
    // ├── segment2.ts             ← 视频切片 3
    // └── segment3.ts             ← 视频切片 4
    class HLSTranscoder {
        public:
            using ptr = std::shared_ptr<HLSTranscoder>;

            // 设置hls参数
            HLSTranscoder(const hls_setttings& settings);
            // 将普通视频文件转换为 HLS 格式
            bool transcode(const std::string& input, const std::string& output);
        
        private:
            // 将 FFmpeg 错误码转换为可读字符串
            const char* avError(int err_code);
        
        private:
            hls_setttings _settings;
    };
}