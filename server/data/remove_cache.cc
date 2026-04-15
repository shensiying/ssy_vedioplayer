#include "remove_cache.h"
#include <message.pb.h>


namespace ssy_videoplayer_data{
    // 1. 通过mq_client对象，构造消息发布者和订阅者对象，以及通过redis对象初始redis操作对象
    //      1. 函数内部定义固定的缓存同步交换机和队列，并进行绑定，以及消息订阅
    RemoveCache::RemoveCache(const ssy_mq::MQClient::ptr& mq_client, const std::shared_ptr<sw::redis::Redis>& redis)
        : _redis(redis) {
            
        ssy_mq::declare_settings settings = {
            .exchange = "delete_cache_exchange",
            .exchange_type = "delayed",         //要使用延时队列
            .queue = "delete_cache_queue",
            .binding_key = "delete_cache_queue",
            .delayed_ttl = 3000
        };

        _publisher = std::make_shared<ssy_mq::Publisher>(mq_client, settings);  
        _subscriber = std::make_shared<ssy_mq::Subscriber>(mq_client, settings);
        _subscriber->consume(std::bind(&RemoveCache::callback, this, std::placeholders::_1, std::placeholders::_2));
    }

    //2. 缓存同步接口，传入缓存key，内部发布删除消息
    bool RemoveCache::syncCache(const std::vector<std::string>& keys) {
        if (keys.empty()) {
            DBG("删除缓存时，目标key列表是空的");
            return true;
        }
        auto rtx = _redis->transaction(false, false);
        auto r = rtx.redis();
        // 1. 构造消息
        api_message::DeleteCacheMsg msg;
        for (auto &key : keys) {
            r.del(key);
            msg.add_key(key);
        }
        // 2，发布消息
        _publisher->publish(msg.SerializeAsString());
        return true;
    }

    //3. 消息订阅回调函数，收到消息后，取出key对缓存进行删除
    void RemoveCache::callback(const char* body, size_t len) {
        // 1. 反序列化消息
        api_message::DeleteCacheMsg msg;
        bool ret = msg.ParseFromArray(body, len);
        if (ret == false) {
            ERR("收到缓存同步消息，但是消息反序列化失败！");
            return;
        }
        auto rtx = _redis->transaction(false, false);
        auto r = rtx.redis();
        int sz = msg.key_size();
        for (int i = 0; i < sz; ++i) {
            r.del(msg.key(i));
            DBG("收到缓存同步消息，删除缓存key: {}", msg.key(i).c_str());
        }
    }
}