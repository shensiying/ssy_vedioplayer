#include "cache_sync.h"

namespace ssy_videoplayer_data {
    CacheSync::CacheSync(const ssy_mq::MQClient::ptr& mq_client,
                        const ssy_mq::declare_settings& settings,
                        ssy_mq::MessageCallback&& callback)
        : _settings(settings) {
            _publisher = std::make_shared<ssy_mq::Publisher>(mq_client, settings);
            _subscriber = std::make_shared<ssy_mq::Subscriber>(mq_client, settings);
            _subscriber->consume(std::move(callback));
        }


    void CacheSync::sync(google::protobuf::Message& message) {
        _publisher->publish(message.SerializeAsString());
    }
}