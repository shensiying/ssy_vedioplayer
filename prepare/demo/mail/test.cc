#include "../../common/mail.h"
#include "../../common/log.h"

ssy_mail::mail_settings settings;

int main() 
{
    ssy_log::logInit();
    settings.username = "m15667077891@163.com";
    settings.password = "FJgVb36mCLJbcHgG";
    settings.url = "smtps://smtp.163.com:465";
    settings.from = "m15667077891@163.com";

    
    auto mail = std::make_unique<ssy_mail::MailClient>(settings);
    bool ret = mail->send("2732529840@qq.com", "666666");

    if (ret) {
        INF("发送邮件成功");
    } else {
        ERR("发送邮件失败");
    }
    
    return 0;
}
