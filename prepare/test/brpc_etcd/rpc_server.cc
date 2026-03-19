#include "../../common/brpc.h"
#include "../../common/log.h"
#include "../../common/etcd.h"
#include "../../demo/brpc/cal.pb.h"


class CalServiceImpl : public cal::CalService {
    public:
        CalServiceImpl() {}
        ~CalServiceImpl() {}
        void Add(::google::protobuf::RpcController* controller,
            const ::cal::AddReq* request,
            ::cal::AddRsp* response,
            ::google::protobuf::Closure* done) override {
            //当done_guard被释放的时候执行done->Run()来完成本次rpc调用
            brpc::ClosureGuard done_guard(done); 
            int result = request->num1() + request->num2();
            response->set_result(result);
        }

};

int main()
{
    CalServiceImpl *cal_service = new CalServiceImpl;
    std::string reg_center_addr = "htttp://169.254.128.1:2379";
    std::string reg_svc_name = "cal";
    std::string reg_svc_addr = "169.254.128.1:9000";

    auto server = ssybrpc::RpcServerFactory::create(9000, cal_service);

    // 进行服务注册
    ssy_etcd::ServiceProvider provider(reg_center_addr, reg_svc_name, reg_svc_addr);
    provider.registry();  // 注册并保活

    server->RunUntilAskedToQuit();
    return 0;
}