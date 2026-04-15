/*
基于消息队列进行封装，实现数据库到缓存的数据同步：双写删除策略
   封装思想：
      1. 将消息发布者和消息订阅者直接封装到一起，创建交换机&队列并进行绑定
      2. 向外提供一个缓存同步接口（传入一个缓存key，内部发布删除消息）
      3. 内部实现消息订阅，订阅同步队列消息，收到消息后，取出key对缓存进行删除
*/
#pragma once
#include <ssy_scaffold/redis.h>
#include <ssy_scaffold/mq.h>
#include <ssy_scaffold/log.h>

namespace ssy_videoplayer_data{
    class RemoveCache {
        public:
            using ptr = std::shared_ptr<RemoveCache>;
            // 1. 通过mq_client对象，构造消息发布者和订阅者对象，以及通过redis对象初始redis操作对象
            //      1. 函数内部定于固定的缓存同步交换机和队列，并进行绑定，以及消息订阅
            RemoveCache(const ssy_mq::MQClient::ptr& mq_client, const std::shared_ptr<sw::redis::Redis>& redis);
            //2. 缓存同步接口，传入缓存key，内部发布删除消息
            bool syncCache(const std::vector<std::string>& keys); 

        private:
            //3. 消息订阅回调函数，收到消息后，取出key对缓存进行删除
            void callback(const char* body, size_t len); 

        private:
            std::shared_ptr<sw::redis::Redis> _redis;  //缓存操作对象
            ssy_mq::Publisher::ptr _publisher;         //消息发布者对象
            ssy_mq::Subscriber::ptr _subscriber;       //消息订阅者对象
    };

    class RemoveCacheFactory {
        public:
            template<typename... Args>
            static RemoveCache::ptr create(Args&&... args) {
                return std::make_shared<RemoveCache>(std::forward<Args>(args)...);
            }
    };
}