#include "../../common/log.h"
#include "../../common/util.h"

#include "../../common/fastdfs.h"




std::string file_test() {

    // 1. 将文件上传到fastdfs服务器
    auto id = ssy_fastdfs::FastdfsClient::upload_from_file("./makefile");
    if (!id) {
        ERR("上传文件失败!");
        abort();
    }
    // 2. 从fastdfs服务器下载到文件
    bool ret = ssy_fastdfs::FastdfsClient::download_to_file(*id, "./makefile.download1");
    if (!ret) {
        ERR("下载文件失败!");
        abort();
    }

    DBG("上传文件成功! file_id: {}", *id);
    return *id;
}


//基于内存的上传下载测试
std::string buff_test() {
    // 1. 从文件中读取数据到内存
    std::string body;
    ssy_util::FileUtil::read("./makefile", body);

    // 2. 从内存上传到fastdfs服务器
    auto id = ssy_fastdfs::FastdfsClient::upload_from_buff(body);
    if (!id) {
        ERR("上传文件失败!");
        abort();
    }

    // 3. 从fastdfs服务器下载到内存
    std::string buff;
    bool ret = ssy_fastdfs::FastdfsClient::download_to_buff(*id, buff);

    // 4. 将内存中的数据写入到文件
    ssy_util::FileUtil::write("./makefile.download2", buff);

    DBG("上传文件成功! file_id: {}", *id);

    return *id;
}


void remove_test(std::vector<std::string> &arr) {
    //删除测试
    for (auto &id : arr) {
        bool ret = ssy_fastdfs::FastdfsClient::remove(id);
        if (!ret) {
            ERR("删除文件失败!");
            abort();
        }
        DBG("删除文件成功! file_id: {}", id); 
    }
}

int main()
{
    ssy_log::logInit();
    ssy_fastdfs::fastdfs_settings settings = {
        .trackers = {"169.254.128.1:22122"}
    };
    ssy_fastdfs::FastdfsClient::init(settings);
    
    std::mutex mtx;
    auto id1 = file_test();
    auto id2 = buff_test();
    
    std::vector<std::string> arr = {id1, id2};
    
    remove_test(arr);
    
    ssy_fastdfs::FastdfsClient::destroy();
    return 0;
}