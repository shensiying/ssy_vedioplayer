#include "../../common/brpc.h"
#include "../../common/log.h"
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
    auto server = ssybrpc::RpcServerFactory::create(9000, cal_service);
    server->RunUntilAskedToQuit();
    return 0;
}