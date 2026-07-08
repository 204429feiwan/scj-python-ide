# SCJ Python IDE

基于 Qt/C++ 的轻量级 Python IDE，集成 AI 编程助手和调试功能。

## 功能特性

- 📝 多标签代码编辑器，支持 Python 语法高亮
- 🤖 集成 DeepSeek AI 编程助手
- 🐍 内置 Python 脚本运行器，支持 pdb 调试
- 🎨 三种主题（暗色 / 亮色 / 儿童粉色）
- 🌐 中英文双语界面
- 📂 项目文件浏览器
- 💡 代码自动补全

## 环境配置

### Python 运行时

本项目使用 Windows Embeddable Python。请按以下步骤配置：

1. 下载 [Python 3.12 Embeddable](https://www.python.org/downloads/windows/)
2. 解压到 `python/` 目录（与 `main.cpp` 同级）
3. 确保 `python/python.exe` 存在

## 构建

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## 运行

```bash
build/SCJ_Python_IDE.exe
```
