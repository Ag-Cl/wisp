#include <iostream>
#include <fstream>
#include <string>
#include <cctype>
#include <vector>
#include <unordered_map>
#include <random>

bool isChinese(unsigned char c);

std::vector<std::string> tokener(const std::string& S);

int getID(const std::string& S);

void test(bool map_test,bool n_gram_test);

std::string generate(int startID,int maxLen);

// ============ 全局变量说明（容易混淆，看这里） ============
// temp_tokens : 【临时】当前这一行分词出来的字符串列表，每读一行就被覆盖
//               例：读「你好吗」→ ["你","好","吗"]
//
// tokens      : 【词表·编号→字】按下标存，tokens[3] = "我"
//               编号就是数组下标（0,1,2...），靠 getID 分配
//               例：tokens = ["你","好","吗","我", ...]
//
// token_key   : 【词表·字→编号】哈希表，token_key["我"] = 3
//               和 tokens 是同一份数据的两个方向，必须同步
//
// bigram      : 【转移统计】bigram[前一个字][后一个字] = 相邻出现次数
//               例：bigram[3][11] = 6 表示「我」后面跟「们」6次
//
// sentences   : 【语料】每句话的编号序列
//               例：sentences[0] = [0,1,2,3,4,5,6,1] 即「你好吗我今天很好」
// ========================================================
std::vector<std::string> temp_tokens;

std::vector<std::string> tokens;

std::unordered_map<std::string,int> token_key;

std::unordered_map<int, std::unordered_map<int,int>> bigram;

std::vector<std::vector<int>> sentences;

int main(){
    std::ifstream file("corpus.txt");
    if (!file){
        std::cerr<<"Can not open the file\n";
        return -1;
    }

    // ---- 读取语料：每行 → 分词 → 转编号 → 存进 sentences ----
    std::string line;

    while (std::getline(file,line)){

        if (line.empty()){
            continue;
        }

        std::vector<int> ids;              // 【临时】当前这句话的编号序列
        temp_tokens = tokener(line);       // 把这一行切成字

        for (auto& toks : temp_tokens){
            ids.push_back(getID(toks));    // 每个字换成编号（新字会分配新编号）
        }
        sentences.push_back(ids);          // 这一句存进语料
    }

    // ---- 统计每对相邻字的出现次数 ----
    for (auto& s : sentences){             // s = 一句话的编号序列
        for (size_t i = 0;i + 1 < s.size();i ++){
            bigram[s[i]][s[i +1 ]]++;      // 「当前字」后面跟「下一个字」次数 +1
        }
    }

    for (int i = 0;i <= 100;i ++){
        std::cout<< generate(token_key["我"],12) << "\n";
    }

    test(false,false);

}

bool isChinese(unsigned char c) {return c >= 0xE0;}

std::vector<std::string> tokener(const std::string& S){
    size_t counter = 0;
    std::vector<std::string> token;
    while (counter < S.size()){
        unsigned char c = S[counter];
        if (isChinese(c)){
            token.push_back(S.substr(counter,3));
            counter += 3;
        }else if(isalpha(c)){
            size_t counter_en = 0;
            while (counter_en < S.size() && isalpha(S[counter ++])){
                counter_en ++;
            }
            counter --;
            token.push_back(S.substr(counter -= counter_en,counter_en));
            counter += counter_en;
            counter ++;
        }else{
            counter ++;
        }
    }
    return token;
}

int getID(const std::string& S){
    // 查：这个词登记过吗？
    auto it = token_key.find(S);
    if (it != token_key.end()){
        return it -> second;               // 登记过 → 返回旧编号
    }
    // 没登记过 → 发新编号 = 当前词表大小（正好是下一个下标）
    int ID = (int)tokens.size();
    token_key[S] = ID;                     // 登记「字 → 编号」
    tokens.push_back(S);                   // 登记「编号 → 字」
    return ID;
}

void test(bool map_test,bool n_gram_test){
    if (map_test){
        // ---- 验证词表 ----
        std::cout <<  "句子数 : "  << sentences.size()
        << "\n词表大小 : " << token_key.size() <<" \n";

        for (auto& [str,id] : token_key){
            std::cout<< "[" << str << " : " << id << "]" ;
        }
    }

    if (n_gram_test){
        // ---- 验证：「我」后面跟过哪些字 ----
        int me = token_key["我"];              // 「我」的编号
        for (auto& kv : bigram[me]) {          // kv.first=下一个字编号, kv.second=次数
            std::cout << tokens[kv.first] << " x" << kv.second << "\n";
        }
    }
}

std::string generate(int startID,int maxLen){
    std::vector<int> out = {startID};
    std::mt19937 rng(std::random_device{}());

    for (int step = 0;step < maxLen;step++){
        int last = out.back();

        if (!bigram.count(last)){
            break;                          // 没有后继，停止生成，保留已有结果
        }

        std::vector<std::pair<int,int>> cands;//次数，编号
        int total = 0;
        for (auto& kv : bigram[last]){
            cands.push_back({kv.second,kv.first});
            total += kv.second;
        }

        std::uniform_int_distribution<int> pick(0,total - 1);
        int r = pick(rng);

        for (auto& c : cands){
            r -= c.first;
            if (r < 0){
                out.push_back((c.second));
                break;
            }
        }
    }

    std::string res;
    for (int id : out){
        res += tokens[id];
    }
    return res;
}