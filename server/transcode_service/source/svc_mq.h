#pragma once
#include "svc_data.h"
#include "svc_worker.h"
#include <ssy_scaffold/mq.h>
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/hls.h>
#include <ssy_scaffold/fastdfs.h>

namespace svc_transcode {

    class TranscodeMQ {
        public:
            using ptr = std::shared_ptr<TranscodeMQ>;
            TranscodeMQ(const SvcData::ptr& svc_data,
                        const ssyhls::HLSTranscoder::ptr& transcoder,
                        const ssy_mq::MQClient::ptr& mq_client,
                        const ssy_mq::declare_settings& trans_settings,
                        const std::string& temp_path,
                        const std::string& access_url);

            bool transcode(const std::string& video_id);

        private:
            void callback(const char* body, size_t len);

        private:
            std::string _access_url;  // fastdfs的访问地址
            std::string _temp_path;   // 临时文件存放路径（存放下载下来的视频文件，以及转码处理时生成的文件）
            SvcData::ptr _svc_data;
            SvcWorker::ptr _worker;
            ssyhls::HLSTranscoder::ptr _transcoder;
            ssy_mq::Subscriber::ptr _subscriber;       //消息订阅者对象
    };
}