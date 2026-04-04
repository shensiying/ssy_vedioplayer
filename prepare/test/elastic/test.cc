#include "../../common/elastic.h"

// int main() {
//     // ssy_elastic::Analysis analysis;
//     // auto analyzer = analysis.analyzer();
//     // auto tokenizer = analyzer->tokenizer("ik_max_word");
//     // tokenizer->type("custom");

//     // std::cout << analysis.to_string() << std::endl;
    
//     // ssy_elastic::Indexer indexer("test");
//     // indexer.tokenizer("ik_max_word")->type("custom");
//     // indexer.field("title")->type("text");
//     // indexer.field("title")->boost(2.0);
//     // indexer.field("title")->index(true);
//     // indexer.field("title")->analyzer("ik_max_word");
//     // indexer.field("content")->type("text");
//     // indexer.field("content")->boost(1.0);
//     // indexer.field("content")->index(true);
//     // indexer.field("content")->analyzer("ik_max_word");

//     ssy_elastic::Searcher searcher("test");
//     auto query = searcher.query();
//     auto must = query->must();
//     must->match("name")->setValue("ssy");
//     must->term("age")->setValue(18);
//     auto should = query->should();
//     should->match("content")->setValue("hello");
//     auto multi_match = query->multi_match();
//     multi_match->appendField("title");
//     multi_match->appendField("content");
//     multi_match->appendField("666");
//     auto must_not = query->must_not();
//     must_not->match("title")->setValue("hello");
    
//     auto term = must_not->term("title");
//     term->setValue("hello");
    
//     auto terms = must_not->terms("title");
//     terms->setValue("hello");
//     terms->setValue("world");


//     std::cout << searcher.to_string() << std::endl;

//     return 0;
// }


#include "../../common/elastic.h"


const std::string index_name = "student";
const std::string url = "http://elastic:123456@169.254.128.1:9200/"; 

void create(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Indexer indexer(index_name);
    indexer.tokenizer("ikmax");
    auto name = indexer.field("name");
    name->analyzer("ikmax");
    name->boost(2.0);
    indexer.field("phone")->type("keyword");
    indexer.field("age")->type("integer");
    indexer.field("skills")->type("text");
    indexer.field("birth")->type("date");
    indexer.field("birth")->index("false");
    auto res = client->create(indexer);
    if (res == false) {
        return ;
    }
}


// 2. 新增数据
void insert(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Inserter inserter(index_name, "1");
    inserter.add("name", "张三");
    inserter.add("phone", "15566667777");
    inserter.add("age", 18);
    inserter.add("birth", "2018-08-19 22:22:33");
    inserter.append("skills", "C++");
    inserter.append("skills", "Java");
    inserter.append("skills", "Python");
    auto res = client->insert(inserter);
    if (res == false) {
        return ;
    }
}
// 3. 更新数据
void update1(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Updater updater(index_name, "1");
    updater.add("name", "李四");
    updater.add("phone", "15566668888");
    updater.add("age", 20);
    updater.append("skills", "Go");
    updater.append("skills", "Rust");
    auto res = client->update(updater);
    if (res == false) {
        return ;
    }
}
void update2(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Inserter inserter(index_name, "1");
    inserter.add("name", "王五");
    inserter.add("phone", "15566669999");
    inserter.add("age", 18);
    inserter.add("birth", "2018-08-19 22:22:33");
    inserter.append("skills", "C++");
    inserter.append("skills", "Java");
    inserter.append("skills", "Python");
    auto res = client->insert(inserter);
    if (res == false) {
        return ;
    }
}
// 4. 查询数据
void select1(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Searcher searcher(index_name);
    auto query = searcher.query();
    query->match("name")->setValue("李四");
    searcher.from(0);
    searcher.size(1);
    auto res = client->search(searcher);
    if (!res) {
        return ;
    }
    std::cout << *ssy_util::JsonUtil::serialize(*res) << std::endl;
}

void select2(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Searcher searcher(index_name);
    auto query = searcher.query();
    // auto must = query->must();
    // must->match("name")->setValue("zhangsan");

    auto should = query->should();
    should->terms("phone")->setValue("15566669999");
    should->terms("phone")->setValue("15533333333");

    // auto must_not = query->must_not();
    // must_not->match("name")->setValue("wangwu");

    auto res = client->search(searcher);
    if (!res) {
        return ;
    }
    std::cout << *ssy_util::JsonUtil::serialize(*res) << std::endl;

}
// 5. 删除数据
void remove1(const ssy_elastic::ESClient::ptr& client) {
    ssy_elastic::Deleter deleter(index_name, "1");
    auto res = client->remove(deleter);
    if (res == false) {
        return ;
    }
}
// 6. 删除索引 
void remove2(const ssy_elastic::ESClient::ptr& client) {
    auto res = client->remove(index_name);
    if (res == false) {
        return ;
    }
}



int main()
{
    std::vector<std::string> urls = {url};
    auto client = std::make_shared<ssy_elastic::ESClient>(urls);

    // create(client);
    // std::this_thread::sleep_for(std::chrono::seconds(1));

    // insert(client);

    // update1(client);
    // select1(client);
    // update2(client);
    // std::this_thread::sleep_for(std::chrono::seconds(1));
    // select2(client);
    // remove1(client);
    remove2(client);
    return 0;
}