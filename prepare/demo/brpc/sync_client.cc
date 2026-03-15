#include <brpc/channel.h>
#include "cal.pb.h"

int main(int argc, char *argv[]) {
    // 1.实例化channeloptions进行参数配置
    brpc::ChannelOptions options;
    options.protocol = "baidu_std";

    // 2. 实例化channel对象
    brpc::Channel channel;
    channel.Init("127.0.0.1:9000", &options);

    // 实例化calservice_stub对象 用于发起rpc请求
    cal::CalService_Stub stub(&channel);

    brpc::Controller cntl;
    cal::AddReq request;
    request.set_num1(10);
    request.set_num2(20);
    cal::AddRsp response;
    stub.Add(&cntl, &request, &response, NULL);

    if(cntl.Failed()) {
        std::cout << "rpc请求 failed: " << cntl.ErrorText() << std::endl;
        return -1;
    }

    std::cout << "rpc请求成功，结果为: " << response.result() << std::endl;
    
    return 0;
}
