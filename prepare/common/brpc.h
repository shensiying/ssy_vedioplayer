#pragma once
#include <butil/logging.h>
#include <brpc/server.h>
#include <brpc/channel.h>
#include <mutex>
#include <optional>

namespace ssybrpc {


using ChannelPtr = std::shared_ptr<brpc::Channel>;

class Channels {
    public:
        using ptr = std::shared_ptr<Channels>;
        
        Channels();

        //1. 新增节点
        void insert(const std::string &addr);

        //2. 删除节点
        void remove(const std::string &addr);

        //3. 获取节点信道
        ChannelPtr selectChannel();

        //4. 获取节点地址
        std::optional<std::string> selectAddr();

    private:
        std::mutex _mtx;
        std::string _svc_name;  // 服务名称
        uint32_t _idx;          // 轮询下标
        std::vector<std::pair<std::string, ChannelPtr>> _channels; // <addr, channel> 节点地址到信道的映射
};

class ChannelsManager {

    public:
        using ptr = std::shared_ptr<ChannelsManager>;
        
        ChannelsManager(){};
        // 添加服务对应的channels
        void setWatch(const std::string& svc_name);
        
        // 新增节点
        void addNode(const std::string& svc_name, const std::string& addr);
        
        // 删除节点
        void delNode(const std::string& svc_name, const std::string& addr);
        
        // 获取节点信道
        ChannelPtr getNode(const std::string& svc_name);
        
        // 获取节点地址
        std::optional<std::string> getNodeAddr(const std::string& svc_name);

    private:

        Channels::ptr findChannels(const std::string& svc_name);

    private:
        std::mutex _mtx;
        std::unordered_map<std::string, Channels::ptr> _maps;   // <服务名称， Channels对象(所有提供服务的节点)>
};

// Closure 主用于异步 RPC 调用
// 当发起异步 RPC 请求时，需要提供一个 Closure 对象，框架会在收到响应后执行该回调
class ClosureFactory {
    public:

        using callback_t = std::function<void()>;
        
        // 创建异步回调对象
        static google::protobuf::Closure* create(callback_t&& cb);

    private:

        struct Object{
            using ptr = std::shared_ptr<Object>;
            callback_t callback;
        };

        static void asyncCallback(const Object::ptr obj);
};

class RpcServerFactory {
    public:
        // 默认svc是堆上new出来的对象，将管理权移交给rpc服务器进行管理
        static std::shared_ptr<brpc::Server> create(int port, google::protobuf::Service* svc);
};

} // namespace ssybrpc