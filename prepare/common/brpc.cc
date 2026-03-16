#include "brpc.h"
#include "log.h"

namespace ssybrpc {
    
Channels::Channels() : _idx(0) {};

void Channels::insert(const std::string& addr) {
    std::unique_lock<std::mutex> lock(_mtx);
    // 1. 实例化channel对象  用于与远程服务通信
    auto channel = std::make_shared<brpc::Channel>();  
    
    // 2 配置通道参数
    brpc::ChannelOptions options;      
    options.protocol = "baidu_std";   // RPC的标准协议
    options.timeout_ms = 30000;
    channel->Init(addr.c_str(), &options);
    
    //3. 将对象添加到vector中
    _channels.push_back(std::make_pair(addr, channel));
}

void Channels::remove(const std::string& addr) {
    std::unique_lock<std::mutex> lock(_mtx);

    for (auto vit = _channels.begin(); vit != _channels.end(); ++vit) {
        if (addr == vit->first) {
            _channels.erase(vit);
            break;
        }
    }
}

ChannelPtr Channels::selectChannel() {
    std::unique_lock<std::mutex> lock(_mtx);
    if (_channels.size() == 0) {
        return ChannelPtr();
    }

    // 获取下标索引
    size_t idx = (_idx++) % _channels.size();

    // 返回下标对应的节点信道
    return _channels[idx].second;
}

std::optional<std::string> Channels::selectAddr() {
    std::unique_lock<std::mutex> lock(_mtx);
    if (_channels.size() == 0) {
        return std::optional<std::string>();
    }
    // 获取下标索引
    size_t idx = (_idx++) % _channels.size();

    // 返回下标对应的节点地址
    return _channels[idx].first;
}


Channels::ptr ChannelsManager::findChannels(const std::string& svc_name) {
    std::unique_lock<std::mutex> lock(_mtx);
    auto it = _maps.find(svc_name);
    if (it == _maps.end()) {
        return Channels::ptr();
    }
    return it->second;
}

void ChannelsManager::setWatch(const std::string& svc_name) {
    // 针对指定服务，初始化构造集合，并添加管理
    std::unique_lock<std::mutex> lock(_mtx);
    auto channels = std::make_shared<Channels>();
    _maps.insert(std::make_pair(svc_name, channels));
}

void ChannelsManager::addNode(const std::string& svc_name, const std::string& addr) {
    // 加锁，查找集合，没找到则直接返回
    // 找到了：获取集合，通过集合，添加节点
    Channels::ptr channels = findChannels(svc_name);

    if (!channels) { 
        DBG("{} 有节点上线：{}, 未找到管理对象", svc_name, addr);
        return; 
    }
    DBG("添加 {} 服务节点 {} 管理", svc_name, addr);
    
    channels->insert(addr);
}

void ChannelsManager::delNode(const std::string& svc_name, const std::string& addr) {
    // 加锁，查找集合，没找到则直接返回
    // 找到了：获取集合，通过集合，删除节点
    Channels::ptr channels = findChannels(svc_name);
    if (!channels) { 
        DBG("{} 有节点下线：{}, 未找到管理对象", svc_name, addr);
        return; 
    }
    DBG("移除 {} 服务节点 {} 管理", svc_name, addr);
    return channels->remove(addr);
}

ChannelPtr ChannelsManager::getNode(const std::string& svc_name) {
    // 加锁，查找集合，没找到则直接返回
    // 找到了：获取集合，通过集合，获取节点
    Channels::ptr channels = findChannels(svc_name);
    if (!channels) { 
        return ChannelPtr(); 
    }
    
    return channels->selectChannel();
}

std::optional<std::string> ChannelsManager::getNodeAddr(const std::string& svc_name) {
    Channels::ptr channels = findChannels(svc_name);
    if (!channels) { 
        return std::optional<std::string>(); 
    }

    return channels->selectAddr();
}


google::protobuf::Closure* ClosureFactory::create(callback_t&& cb) {
    auto obj = std::make_shared<Object>();
    obj->callback = std::move(cb);
    
    return brpc::NewCallback(&ClosureFactory::asyncCallback, obj);
}

void ClosureFactory::asyncCallback(const Object::ptr obj) {
    obj->callback();
}


std::shared_ptr<brpc::Server> RpcServerFactory::create(int port, google::protobuf::Service* svc) {
    // 配置服务器参数
    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;

    auto server = std::make_shared<brpc::Server>();

    // 向服务器添加服务
    int ret = server->AddService(svc, brpc::SERVER_OWNS_SERVICE);
    if (ret == -1) {
        ERR("添加RPC服务失败!");
        abort();
    }
    ret = server->Start(port, &options);
    if (ret == -1) {
        ERR("启动服务器失败!");
        abort();
    }
    return server;
}

} // namespace ssybrpc


