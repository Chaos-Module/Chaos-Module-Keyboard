# Chaos-Module-Keyboard

Apache-2.0 独立 Cube 输入服务，支持 P67 3.101.043 / N67 3.1.190。
Core 默认打包、默认启用。模块管理 → 键盘 → 进入模块 → 测试。
不在 Core 主页或工具更多注册入口。停用后公共输入请求返回不可用。

按 Figma 281:41 / 281:47 / 281:53 与固定功能栏280:225 / 280:150 /
280:74实现英文大小写、数字符号、空格、按Unicode字符退格和收起。
字母/符号区横向滚动，功能栏固定；收起保留结果，标题返回取消。
输入最多512 UTF-8字节，当前仅单会话；支持中文全拼及离线词组候选。
所有UI经公开Cube SDK调用共享组件。字体/整数描边差异见组件库README。

模块页面显示“测试”和最近一次输入结果；其他模块使用host可选80字节输入尾部。
宿主复制输入与结果，无借用指针跨回调保留。API见Core sdk/include/cube_plugin.h。
编译由Core `python3 build.py --all`默认完成，也可参与`--approve-cube all`。
主机与ARM模型验证分别记录；尚待真机手势、字体及持续输入验证。
无已授权公共远端，目前仅在modules内初始化的本地子仓库，正式发布前需发布提交。

## 中文输入（0.3.0）

默认中文全拼；收起键右侧独立47px按钮直接切换中文/英文（中文页显示EN，英文/符号页显示中）；英文123键进入符号页。按空格选当前首候选，
点候选可选词，词组前缀选择后保留剩余拼音。退格先删拼音，再按Unicode字符删正文。
“上一组/下一组候选”每组12词，候选栏内横向滑动；收起接受剩余首选词，无候选时保留原拼音。
标题返回取消；新会话generation重置拼音，避免返回取消后残留。最多32个待组合字母、正文512字节。
这是全拼词组输入，未实现简拼、模糊音、整句统计解码、自学习或联想下一词。

词库来自AOSP PinyinIME commit `49aebad1c1cfbbcaa9288ffed5161e79e57c3679` 的
`jni/data/rawdict_utf16_65105_freq.txt`，65,105条，38,991个全拼键。
原始gzip、SHA-256及原NOTICE位于third_party/aosp；无删词或额外词表拼接。
自写tools/generate_dictionary.py以32键块前缀压缩，生成索引和UTF-8词条；约724KiB只读数据，
不引入AOSP输入法引擎源码。正常构建不访问网络。包内resources/licenses附带Apache许可和AOSP声明。

字母、符号、候选栏的滚动由共享组件及精确目标Backend保存恢复，输入/退格/选词不回到开头。
运行`clang -I <Core>/sdk/include src/main.c tests/module.c -o /tmp/keyboard-tests`和
`clang tests/pinyin.c -o /tmp/pinyin-tests`验证模块与索引。

2026-12-11：不再用480px文件查看面板展示正文并把拼音放在下方；改用UI64字节可选input_preview，
实时显示正文UTF-8尾部和待组合拼音，输入卡片适合204px编辑区域。Core保留延迟绘制期间的连续字符/退格事件，
候选及切换事件仍等待新帧，防止旧候选索引选中不同词。旧版Chaos只作为可见行为参考，不复制AGPL实现。
