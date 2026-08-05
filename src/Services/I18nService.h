#ifndef I18N_SERVICE_H
#define I18N_SERVICE_H

#include <string>
#include <unordered_map>
#include <States/GlobalState.h>

class I18n {
public:
    static std::string tr(const std::string& key) {
        if (GlobalState::getInstance().getSelectedLanguage() == "Chinese") {
            static const std::unordered_map<std::string, std::string> dict = {
                {"Settings", "设置"},
                {" Keyboard ", "键盘"},
                {"Brightness", "亮度"},
                {"Theme Color", "主题颜色"},
                {" Language ", "语言"},
                {"Screen off", "息屏时间"},
                {"Vault lock", "锁定时间"},
                {"  About   ", "关于"},
                {"Open Vault", "打开密码库"},
                {"Create Vault", "创建密码库"},
                {"Import CSV", "导入CSV"},
                {"Close Vault", "关闭密码库"},
                {"Back to the Menu", "返回主菜单"},
                {"Close the vault ?", "是否关闭密码库？"},
                {"Overwrite ", "是否覆盖 "},
                {"SD Vault", "SD卡密码库"},
                {"NVS Vault", "NVS密码库"},
                {"My Passwords", "我的密码"},
                {"New Password", "新建密码"},
                {"Del Password", "删除密码"},
                {"Select Field", "选择字段"},
                {"Update Field", "更新字段"},
                {"Send to USB", "发送至USB"},
                {"Show Help", "帮助"},
                {"Title", "标题"},
                {"User", "账号"},
                {"Mail", "邮箱"},
                {"Pass", "密码"},
                {"Web", "网址"},
                {"Note", "备注"},
                {"Choose Keyboard", "选择键盘布局"},
                {"Region Layout", "区域布局"},
                {"Press OK to select", "按OK键选择"},
                {"Inactivity", "长时间未操作"},
                {"Vault has been locked", "密码库已锁定"},
                {"Create a new vault", "创建新密码库"},
                {"Loading...", "加载中..."},
                {"SD card not found", "未找到SD卡"},
                {"Enter the vault name", "输入密码库名称"},
                {"Vault already exists", "密码库已存在"},
                {"Erase the vault ?", "是否擦除密码库？"},
                {"Vault Password", "密码库密码"},
                {"Enter master password", "输入主密码"},
                {"Repeat Password", "重复主密码"},
                {"Repeat master password", "重复主密码"},
                {"Do not match", "密码不匹配"},
                {"Creating vault...", "正在创建密码库..."},
                {"No vault loaded", "未加载密码库"},
                {"Failed to load vault", "加载密码库失败"},
                {"Invalid vault data", "无效的密码库数据"},
                {"Failed to save vault", "保存密码库失败"},
                {"Load the SD card", "加载SD卡"},
                {"Loaded successfully", "加载成功"},
                {"Invalid Password", "密码错误"},
                {"Invalid File", "无效的文件"},
                {"No elements found", "未找到元素"},
                {"Open encrypted vault", "打开加密密码库"},
                {"Import CSV File", "导入CSV文件"},
                {"Loading SD...", "正在加载SD卡..."},
                {"Not a .csv file", "不是CSV文件"},
                {"No files found", "未找到文件"},
                {"Select CSV", "选择CSV"},
                {"Vault exists", "密码库已存在"},
                {"Security Check", "安全检查"},
                {"Enter current vault pwd", "输入当前密码库密码"},
                {"Verifying...", "验证中..."},
                {"Wrong Password!", "密码错误！"},
                {"Reading CSV...", "正在读取CSV..."},
                {"Empty CSV File", "空的CSV文件"},
                {"No valid entries", "没有有效的条目"},
                {"New Vault Password", "新密码库密码"},
                {"Enter new master pwd", "输入新主密码"},
                {"Encrypting Vault...", "正在加密密码库..."},
                {"CSV Imported!", "CSV导入完成！"},
                {"Passwords Limit", "密码数量上限"},
                {"Can't save more passwords", "无法保存更多密码"},
                {"Create a new Entry", "创建新条目"},
                {"Enter service name", "输入服务名称"},
                {"Username or Email", "用户名或邮箱"},
                {"Enter username", "输入用户名"},
                {"Account Password", "账户密码"},
                {"Enter password", "输入密码"},
                {"Notes (Optionnal)", "备注(可选)"},
                {"Enter notes (OK to pass)", "输入备注(按OK跳过)"},
                {"Password added", "密码已添加"},
                {"Successfully created", "创建成功"},
                 {"Modify the value", "修改值"},
                {"modify", "修改"},
                {"type", "发送"},
                {"Keyboard", "键盘"},
                {"Ctrl: Switch IME. GO: Exit", "按Ctrl切输入法，按GO键退出"},
                {"Typed & Sent:", "已输入并发送："},
                {"ESC to exit, Ctrl to switch IME", "按ESC退出，按Ctrl切换输入法"},
                {"Field updated", "字段已更新"},
                {"No passwords to delete", "没有可删除的密码"},
                {"Select to remove", "选择要删除的密码"},
                {"Erase Password", "擦除密码"},
                {"Saving...", "保存中..."},
                {"No results", "无结果"},
                {"Plug in USB as keyboard", "提示可以插入USB作为键盘使用"},
                {"Type to search", "输入以搜索"}
            };
            auto it = dict.find(key);
            if (it != dict.end()) {
                return it->second;
            }
        }
        return key;
    }
};

#endif // I18N_SERVICE_H
