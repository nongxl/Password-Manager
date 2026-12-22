#include "IME.h"

#define _log(...) Serial.printf(__VA_ARGS__)

static const uint8_t IME_MAGIC[4] = {'I', 'M', 'E', '4'};

extern const uint8_t _binary_src_Services_IME_ime_table_bin_start[];
extern const uint8_t _binary_src_Services_IME_ime_table_bin_end[];

// Parse the IME3 header + prefix index from the start of the dictionary blob.
// `total` is the whole (padded) slot size; `_count` bounds the real records.
bool IME::parseHeader(const uint8_t *hdrIndex, size_t total)
{
    if (memcmp(hdrIndex, IME_MAGIC, 4) != 0)
    {
        _log("[IME] bad dictionary magic\n");
        return false;
    }

    _scheme = (Scheme)hdrIndex[4];
    _codeLen = hdrIndex[5];
    if (_codeLen < 1 || _codeLen > MAX_CODE_LEN)
    {
        _log("[IME] bad codeLen %d\n", _codeLen);
        return false;
    }
    _recordSize = _codeLen + POOLREF_SIZE;

    // Max letters the user may type per scheme.
    switch (_scheme)
    {
    case PINYIN:    _maxCode = 16; break;
    case SHUANGPIN: _maxCode = 2; break;
    case WUBI:
    default:        _maxCode = 4; break;
    }

    _count = (uint32_t)hdrIndex[8] | ((uint32_t)hdrIndex[9] << 8) |
             ((uint32_t)hdrIndex[10] << 16) | ((uint32_t)hdrIndex[11] << 24);

    _poolBytes = (uint32_t)hdrIndex[12] | ((uint32_t)hdrIndex[13] << 8) |
                 ((uint32_t)hdrIndex[14] << 16) | ((uint32_t)hdrIndex[15] << 24);

    _recordBase = HEADER_SIZE + (size_t)INDEX_ENTRIES * 4;
    _poolBase = _recordBase + (size_t)_count * _recordSize;

    size_t need = _poolBase + _poolBytes;
    if (_count == 0 || need > total)
    {
        _log("[IME] dictionary size mismatch: need %u, have %u\n",
             (unsigned)need, (unsigned)total);
        return false;
    }

    // Copy the prefix index into RAM (little-endian uint32s, 2.7 KB).
    _index.resize(INDEX_ENTRIES);
    for (int k = 0; k < INDEX_ENTRIES; k++)
    {
        const uint8_t *p = hdrIndex + HEADER_SIZE + (size_t)k * 4;
        _index[k] = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                    ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    }
    return true;
}

bool IME::begin()
{
    if (_loaded)
        return true;

    // Dictionary is memory-mapped in flash - no SD, no file handle.
    _blob = _binary_src_Services_IME_ime_table_bin_start;
    _blobSize = (size_t)(_binary_src_Services_IME_ime_table_bin_end - _binary_src_Services_IME_ime_table_bin_start);
    if (_blobSize < HEADER_SIZE || !parseHeader(_blob, _blobSize))
    {
        _blob = nullptr;
        return false;
    }
    _loaded = true;
    static const char *NAMES[] = {"Wubi", "Pinyin", "Shuangpin"};
    _log("[IME] ready: %s, %u records, codeLen %d (embedded in flash)\n",
         NAMES[_scheme <= SHUANGPIN ? _scheme : 0], (unsigned)_count, _codeLen);
    return true;
}

// Read the code of record `i` (NUL-terminated) from the flash blob.
bool IME::readCode(uint32_t i, char out[MAX_CODE_LEN + 1])
{
    const uint8_t *rec = _blob + _recordBase + (size_t)i * _recordSize;
    int n = 0;
    for (; n < _codeLen && rec[n]; n++)
        out[n] = (char)rec[n];
    out[n] = '\0';
    return true;
}

// Read record `i`'s hanzi/phrase from the string pool. The record stores a
// uint24 LE offset into the pool + a 1-byte length; the text is raw UTF-8.
bool IME::readWord(uint32_t i, String &out)
{
    const uint8_t *ref = _blob + _recordBase + (size_t)i * _recordSize + _codeLen;
    size_t off = (size_t)ref[0] | ((size_t)ref[1] << 8) | ((size_t)ref[2] << 16);
    size_t len = ref[3];
    if (len == 0 || off + len > _poolBytes)
        return false;
    const char *p = (const char *)(_blob + _poolBase + off);
    out = "";
    out.reserve(len);
    for (size_t k = 0; k < len; k++)
        out += p[k];
    return true;
}

char IME::getPinyinInitial(const char *utf8, size_t len) const
{
    if (!utf8 || len == 0)
        return 0;
    unsigned char c0 = static_cast<unsigned char>(utf8[0]);
    if (c0 < 0x80)
    {
        if (c0 >= 'A' && c0 <= 'Z')
            return static_cast<char>(c0 + 32);
        return static_cast<char>(c0);
    }
    if (!_loaded || !_blob || _scheme != PINYIN)
        return 0;
    for (uint32_t i = 0; i < _count; i++)
    {
        const uint8_t *rec = _blob + _recordBase + (size_t)i * _recordSize;
        const uint8_t *ref = rec + _codeLen;
        size_t off = (size_t)ref[0] | ((size_t)ref[1] << 8) | ((size_t)ref[2] << 16);
        size_t wlen = ref[3];
        if (wlen == len && off + wlen <= _poolBytes)
        {
            if (memcmp(_blob + _poolBase + off, utf8, len) == 0)
            {
                unsigned char ch = rec[0];
                if (ch >= 'A' && ch <= 'Z')
                    ch += 32;
                return static_cast<char>(ch);
            }
        }
    }
    return 0;
}

void IME::setActive(bool on)
{
    _active = on;
    reset();
}

void IME::reset()
{
    _code = "";
    _all.clear();
    _page.clear();
    _pageStart = 0;
}

// Narrow to the record window that can match the first one/two typed letters,
// using the RAM prefix index. With no index (legacy WUB1) this is [0,_count).
void IME::searchWindow(const char *code, int len, uint32_t &lo, uint32_t &hi)
{
    lo = 0;
    hi = _count;
    if (_index.empty() || len < 1)
        return;

    int c0 = code[0] - 'a';
    if (c0 < 0 || c0 >= 26)
        return; // out of a-z: keep full range (shouldn't happen)

    if (len == 1)
    {
        // all codes starting with c0: buckets [c0*26 .. (c0+1)*26)
        lo = _index[c0 * 26];
        hi = _index[(c0 + 1) * 26];
        return;
    }

    int c1 = code[1] - 'a';
    if (c1 < 0 || c1 >= 26)
        return;
    int k = c0 * 26 + c1;
    lo = _index[k];
    hi = _index[k + 1]; // sentinel guarantees k+1 <= INDEX_ENTRIES-1
}

struct PhraseEntry
{
    const char *full;   // full pinyin (e.g. "mima")
    const char *abbr;   // initials / jianpin (e.g. "mm")
    const char *text;   // UTF-8 phrase
};

// Built-in high-frequency phrases stored in Flash (covers password manager & daily use).
static const PhraseEntry kPhraseTable[] = {
    // 密码管理 & 账号安全
    {"mima", "mm", "密码"},
    {"zhanghao", "zh", "账号"},
    {"zhanghu", "zh", "账户"},
    {"yonghu", "yh", "用户"},
    {"yonghuming", "yhm", "用户名"},
    {"youxiang", "yx", "邮箱"},
    {"shouji", "sj", "手机"},
    {"shoujihao", "sjh", "手机号"},
    {"dianhua", "dh", "电话"},
    {"wangzhan", "wz", "网站"},
    {"wangzhi", "wz", "网址"},
    {"denglu", "dl", "登录"},
    {"zhuce", "zc", "注册"},
    {"beizhu", "bz", "备注"},
    {"biaoti", "bt", "标题"},
    {"shezhi", "sz", "设置"},
    {"yanzheng", "yz", "验证"},
    {"yanzhengma", "yzm", "验证码"},
    {"anquan", "aq", "安全"},
    {"jiami", "jm", "加密"},
    {"jiemi", "jm", "解密"},
    {"beifen", "bf", "备份"},
    {"huifu", "hf", "恢复"},
    {"daoru", "dr", "导入"},
    {"daochu", "dc", "导出"},
    {"shanchu", "sc", "删除"},
    {"xiugai", "xg", "修改"},
    {"gengxin", "gx", "更新"},
    {"baocun", "bc", "保存"},
    {"fuzhi", "fz", "复制"},
    {"zhantie", "zt", "粘贴"},
    {"sousuo", "ss", "搜索"},
    {"chaxun", "cx", "查询"},
    {"tianjia", "tj", "添加"},
    {"xinjian", "xj", "新建"},
    {"guanli", "gl", "管理"},
    {"yinhang", "yh", "银行"},
    {"yinhangka", "yhk", "银行卡"},
    {"xinyongka", "xyk", "信用卡"},
    {"zhifu", "zf", "支付"},
    {"zhifubao", "zfb", "支付宝"},
    {"weixin", "wx", "微信"},
    {"gongsi", "gs", "公司"},
    {"gongzuo", "gz", "工作"},
    {"geren", "gr", "个人"},
    {"jiating", "jt", "家庭"},
    {"wendang", "wd", "文档"},
    {"wenjian", "wj", "文件"},
    {"ruanjian", "rj", "软件"},
    {"xitong", "xt", "系统"},
    {"fuwuqi", "fwq", "服务器"},
    {"shujuku", "sjk", "数据库"},
    {"luyouqi", "lyq", "路由器"},
    {"wuxian", "wx", "无线"},
    {"wangluo", "wl", "网络"},
    {"kefu", "kf", "客服"},
    {"huiyuan", "hy", "会员"},
    {"gouwu", "gw", "购物"},
    {"taobao", "tb", "淘宝"},
    {"jingdong", "jd", "京东"},
    {"baidu", "bd", "百度"},
    {"tengxun", "tx", "腾讯"},
    {"aliyun", "aly", "阿里云"},
    {"huawei", "hw", "华为"},
    {"pingguo", "pg", "苹果"},
    {"guge", "gg", "谷歌"},
    {"weiruan", "wr", "微软"},
    {"wenti", "wt", "问题"},
    {"daan", "da", "答案"},
    {"tishi", "ts", "提示"},
    {"kaiguan", "kg", "开关"},
    {"suoding", "sd", "锁定"},
    {"jiesuo", "js", "解锁"},
    {"chongzhi", "cz", "重置"},
    {"shengji", "sj", "升级"},
    {"banben", "bb", "版本"},
    // 日常高频词语
    {"nihao", "nh", "你好"},
    {"women", "wm", "我们"},
    {"nimen", "nm", "你们"},
    {"tamen", "tm", "他们"},
    {"zhege", "zg", "这个"},
    {"nage", "ng", "那个"},
    {"shenme", "sm", "什么"},
    {"zenme", "zm", "怎么"},
    {"weishenme", "wsm", "为什么"},
    {"keyi", "ky", "可以"},
    {"buxing", "bx", "不行"},
    {"meiyou", "my", "没有"},
    {"xuyao", "xy", "需要"},
    {"yinggai", "yg", "应该"},
    {"yinwei", "yw", "因为"},
    {"suoyi", "sy", "所以"},
    {"ruguo", "rg", "如果"},
    {"danshi", "ds", "但是"},
    {"xianzai", "xz", "现在"},
    {"jintian", "jt", "今天"},
    {"mingtian", "mt", "明天"},
    {"zuotian", "zt", "昨天"},
    {"shijian", "sj", "时间"},
    {"riqi", "rq", "日期"},
    {"dizhi", "dz", "地址"},
    {"mingzi", "mz", "名字"},
    {"mingcheng", "mc", "名称"},
    {"neirong", "nr", "内容"},
    {"xinxi", "xx", "信息"},
    {"xiaoxi", "xx", "消息"},
    {"zhongguo", "zg", "中国"},
    {"beijing", "bj", "北京"},
    {"shanghai", "sh", "上海"},
    {"shenzhen", "sz", "深圳"},
    {"guangzhou", "gz", "广州"},
    {"chenggong", "cg", "成功"},
    {"shibai", "sb", "失败"},
    {"kaishi", "ks", "开始"},
    {"jieshu", "js", "结束"},
    {"queding", "qd", "确定"},
    {"quxiao", "qx", "取消"},
    {"fanhui", "fh", "返回"},
    {"jixu", "jx", "继续"},
    {"wancheng", "wc", "完成"},
    {"zhongyao", "zy", "重要"},
    {"changyong", "cy", "常用"},
    {"qita", "qt", "其他"},
    {"quanbu", "qb", "全部"},
    {"moren", "mr", "默认"},
    {"ziyou", "zy", "自由"},
    {"ceshi", "cs", "测试"},
    {"shiyong", "sy", "使用"},
    {"banzhu", "bz", "帮助"},
    {"shuoming", "sm", "说明"},
    {"lianxi", "lx", "联系"},
    {"xiezuo", "xz", "写作"},
    {"jilu", "jl", "记录"},
    {"riji", "rj", "日记"},
    {"biji", "bj", "笔记"},
    {"jishiben", "jsb", "记事本"},
};

static const size_t kPhraseCount = sizeof(kPhraseTable) / sizeof(kPhraseTable[0]);

static bool addUniqueCandidate(std::vector<String> &list, const char *text)
{
    for (const auto &e : list)
        if (e == text)
            return false;
    list.push_back(text);
    return true;
}

void IME::lookup()
{
    _all.clear();
    _pageStart = 0;

    if (!_loaded || _code.length() == 0)
    {
        buildPage();
        return;
    }

    const char *q = _code.c_str();
    int qlen = _code.length();

    // 1. In Pinyin mode, match built-in phrases (exact full/abbr first, then prefix).
    if (_scheme == PINYIN)
    {
        // Exact full pinyin matches first (highest priority).
        for (size_t i = 0; i < kPhraseCount && _all.size() < 60; i++)
        {
            if (strcmp(kPhraseTable[i].full, q) == 0)
                addUniqueCandidate(_all, kPhraseTable[i].text);
        }
        // Exact jianpin (initials) matches when typing 2+ letters.
        if (qlen >= 2)
        {
            for (size_t i = 0; i < kPhraseCount && _all.size() < 60; i++)
            {
                if (strcmp(kPhraseTable[i].abbr, q) == 0)
                    addUniqueCandidate(_all, kPhraseTable[i].text);
            }
        }
        // Prefix matches on full pinyin when typing 3+ letters.
        if (qlen >= 3)
        {
            for (size_t i = 0; i < kPhraseCount && _all.size() < 60; i++)
            {
                if (strncmp(kPhraseTable[i].full, q, qlen) == 0 && strcmp(kPhraseTable[i].full, q) != 0)
                    addUniqueCandidate(_all, kPhraseTable[i].text);
            }
        }
    }

    // 2. Look up single characters / table entries if code fits in table codeLen.
    if (qlen <= _codeLen)
    {
        // Jump straight to the small record window for this prefix, then binary
        // search for the first record whose code >= the typed prefix within it.
        uint32_t lo, hi;
        searchWindow(q, qlen, lo, hi);
        uint32_t scanEnd = hi; // remember the window end for the forward scan
        while (lo < hi)
        {
            uint32_t mid = lo + (hi - lo) / 2;
            char code[7];  // MAX_CODE_LEN + 1
            if (!readCode(mid, code))
                break;
            if (strncmp(code, q, qlen) < 0)
                lo = mid + 1;
            else
                hi = mid;
        }

        // Walk forward collecting every record whose code starts with the prefix,
        // de-duplicating hanzi (the table can list the same char under several codes).
        // scanEnd bounds the walk to the prefix window from the index.
        for (uint32_t i = lo; i < scanEnd; i++)
        {
            char code[7];  // MAX_CODE_LEN + 1
            if (!readCode(i, code))
                break;
            if (strncmp(code, q, qlen) != 0)
                break;

            String h;
            if (!readWord(i, h))
                break;

            addUniqueCandidate(_all, h.c_str());

            // cap to keep paging snappy
            if (_all.size() >= 60)
                break;
        }
    }

    buildPage();
}

void IME::buildPage()
{
    _page.clear();
    for (int i = _pageStart; i < (int)_all.size() && (int)_page.size() < PAGE_SIZE; i++)
        _page.push_back(_all[i]);
}

bool IME::commit(int idx, String &out)
{
    if (idx < 0 || idx >= (int)_page.size())
        return false;
    out = _page[idx];
    reset();
    return true;
}

bool IME::handleKey(int key, String &out)
{
    if (!_active)
        return false;

    // letters a-z (and A-Z) build the code (cap depends on the scheme)
    if ((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z'))
    {
        if ((int)_code.length() < _maxCode)
        {
            _code += (char)tolower(key);
            lookup();
        }
        return true;
    }

    // nothing in progress: only the explicit control keys below are ours,
    // everything else (including normal punctuation) goes to the editor.
    if (_code.length() == 0)
        return false;

    // digits select a candidate on the current page (1..9)
    if (key >= '1' && key <= '9')
    {
        if (commit(key - '1', out))
            return true;
        return true; // consumed even if out of range
    }

    // space commits the first candidate
    if (key == ' ')
    {
        if (_page.size() > 0)
            commit(0, out);
        else
            reset(); // no match - just drop the bad code
        return true;
    }

    // enter commits the typed letters as-is? No - clear, treat enter as commit#1
    if (key == '\n')
    {
        if (_page.size() > 0)
            commit(0, out);
        else
            reset();
        return true;
    }

    // backspace removes the last code letter
    if (key == '\b')
    {
        _code.remove(_code.length() - 1);
        if (_code.length() == 0)
            reset();
        else
            lookup();
        return true;
    }

    // ESC cancels the whole composition
    if (key == 27)
    {
        reset();
        return true;
    }

    // paging: '-' / ';' / ',' previous page, '=' / '\'' / '.' next page.
    if (key == '-' || key == ';' || key == ',')
    {
        if (_pageStart - PAGE_SIZE >= 0)
        {
            _pageStart -= PAGE_SIZE;
            buildPage();
        }
        return true;
    }
    if (key == '=' || key == '\'' || key == '.')
    {
        if (_pageStart + PAGE_SIZE < (int)_all.size())
        {
            _pageStart += PAGE_SIZE;
            buildPage();
        }
        return true;
    }

    // Any other key while composing (e.g. punctuation): commit the best
    // candidate and consume the key.
    if (_page.size() > 0)
    {
        commit(0, out);
        return true;
    }

    // Unmatched code + unknown key: drop the dead code, consume the key.
    reset();
    return true;
}
