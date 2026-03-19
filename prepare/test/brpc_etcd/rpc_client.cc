#include "../../common/brpc.h"
#include "../../common/etcd.h"
#include "../../common/log.h"
#include "../../demo/brpc/cal.pb.h"

int main()
{
    // 进来后，先初始化日志系统
    ssy_log::logInit();

    std::string reg_center_addr = "htttp://169.254.128.1:2379";
    std::string reg_svc_name = "cal";

    // 0. 实例化服务节点管理对象
    ssybrpc::ChannelsManager scs;

    scs.setWatch(reg_svc_name);  // 增加服务

    auto online_callback = std::bind(&ssybrpc::ChannelsManager::addNode, &scs, std::placeholders::_1, std::placeholders::_2);
    auto offline_callback = std::bind(&ssybrpc::ChannelsManager::delNode, &scs, std::placeholders::_1, std::placeholders::_2);

    ssy_etcd::ServiceWatcher watcher(reg_center_addr, online_callback, offline_callback);
    watcher.watch();

    // 2. 获取节点对应的channel
    auto channel = scs.getNode(reg_svc_name);
    while (!channel) {
        ERR("没有可供调用的服务！");
        channel = scs.getNode(reg_svc_name);
    }
    
    // 3. 发起rpc请求：实例化stub对象，new出req，rsp，异步回调对象
    brpc::Controller* cntl = new brpc::Controller;
    cal::AddReq *request = new cal::AddReq;
    request->set_num1(22);
    request->set_num2(333);
    cal::AddRsp *response = new cal::AddRsp;
    
    auto closure = ssybrpc::ClosureFactory::create([=](){
        std::unique_ptr<brpc::Controller> cntl_guard(cntl);
        std::unique_ptr<cal::AddReq> req_guard(request);
        std::unique_ptr<cal::AddRsp> rsp_guard(response);
        if (cntl_guard->Failed() == true) {
            std::cout << "rpc请求失败: " << cntl_guard->ErrorText() << std::endl;
            return ;
        }
        std::cout << rsp_guard->result() << std::endl;
    });
    
    cal::CalService_Stub stub(channel.get());   // 创建一个 BRPC 客户端存根对象
    stub.Add(cntl, request, response, closure);  // 发起异步 RPC 调用
    std::cout << "===================================\n";
    while(1){

    }

    return 0;
}