#pragma once

#include <ssy_scaffold/log.h>
#include "svc_mq.h"
#include "svc_data.h"


namespace svc_transcode {

    class TranscodeServer {
        public:
            using ptr = std::shared_ptr<TranscodeServer>;

            TranscodeServer(const TranscodeMQ::ptr& tmq, const ssy_mq::MQClient::ptr& mq_client);
            void wait();

        private:
            TranscodeMQ::ptr _tmq;
            ssy_mq::MQClient::ptr _mq_client;
    };

    class TranscodeServerBuilder {
        public:
            TranscodeServerBuilder() = default;
            ~TranscodeServerBuilder() = default;
            TranscodeServerBuilder& withTempDir(const std::string& path);
            TranscodeServerBuilder& withHLSBaseUrl(const std::string& base_url);
            TranscodeServerBuilder& withMqUrl(const std::string& mq_url);
            TranscodeServerBuilder& withMqTranscodeSettings(const std::string& mq_settings);
            TranscodeServerBuilder& withMysqlSettings(const ssy_odb::mysql_settings& mysql_settings);
            TranscodeServerBuilder& withFDFSSettings(const ssy_fastdfs::fastdfs_settings& fdfs_settings);
            TranscodeServerBuilder& withHLSSettings(const ssyhls::hls_setttings& hls_settings);
            TranscodeServer::ptr build();
        private:
            std::string _temp_dir;
            std::string _base_url;
            std::string _mq_url;
            ssy_mq::declare_settings _mq_transcode_settings;
            ssy_odb::mysql_settings _mysql_settings;
            ssy_fastdfs::fastdfs_settings _fdfs_settings;
            ssyhls::hls_setttings _hls_settings;
    };
}