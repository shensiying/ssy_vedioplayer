#pragma once
#include <google/protobuf/message.h>
#include <ssy_scaffold/mq.h>

namespace ssy_videoplayer_data {

    class CacheSync {
        public:
            using ptr = std::shared_ptr<CacheSync>;
            
            CacheSync(const ssy_mq::MQClient::ptr& mq_client,
                        const ssy_mq::declare_settings& settings,
                        ssy_mq::MessageCallback&& callback);

            void sync(google::protobuf::Message& message);

        private:
            ssy_mq::declare_settings _settings;
            ssy_mq::Publisher::ptr _publisher;
            ssy_mq::Subscriber::ptr _subscriber;
    };
}