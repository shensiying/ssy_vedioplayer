#include <functional>
#include <message.pb.h>
#include "svc_mq.h"


namespace svc_file {
    // 实例化类成员，在实例化_subscriber的时候需要先构造对象，声明交换机和队列，订阅队列消息
    FileRemoveMQ::FileRemoveMQ(const SvcData::ptr& svc_data, 
            const ssy_mq::MQClient::ptr& mq_client,
            const ssy_mq::declare_settings& settings)
        : _svc_data(svc_data)
        , _subscriber(ssy_mq::MQFactory::create<ssy_mq::Subscriber>(mq_client, settings)) {
        _subscriber->consume(std::bind(&FileRemoveMQ::callback, this, std::placeholders::_1, std::placeholders::_2));
    }

    //订阅队列消息的回调处理函数：接收消息获取文件ID，删除文件数据和文件元信息
    void FileRemoveMQ::callback(const char *body, size_t len) {
        try {
            api_message::DeleteFileMsg msg;
            bool ret = msg.ParseFromArray(body, len);
            if (ret == false) {
                ERR("文件删除消息反序列化失败！");
                return;
            }
            // 遍历文件ID
            // 1. 获取文件元信息
            // 2. 根据文件元信息中的文件存储路径，通过fdfs_client删除文件
            // 3. 删除文件元信息
            int sz = msg.file_id_size();
            for (int i = 0; i < sz; ++i) {
                auto file = _svc_data->getFileMeta(msg.file_id(i));
                if (file.get() == nullptr) {
                    ERR("文件ID[{}]不存在！", msg.file_id(i));
                    continue;
                }
                std::string path = file->path();
                ssy_fastdfs::FastdfsClient::remove(path);
                _svc_data->removeFileMeta(msg.file_id(i));
                DBG("文件删除完毕: {}- {}", msg.file_id(i), path);
            }
        } catch (const std::exception& e) {
            ERR("文件删除消息处理异常: {}", e.what());
        }
    }
}