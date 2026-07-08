# Python 运行时配置

## 一键打包

在项目根目录运行 `deploy.bat`，会自动：

1. 从 `cmake-build-release`（或 `cmake-build-debug`）复制 exe 与 Qt 运行时
2. 复制 `python/`（Embeddable Python）和 `projects/` 示例
3. 输出到 `dist/EasyPythonIDE/`，并生成 `dist/EasyPythonIDE.zip`

## 解释器查找顺序

程序按以下优先级自动查找 `python.exe`：

1. **内置**：从程序目录向上逐级查找 `python/python.exe` 或 `runtime/python/python.exe`
2. **系统 PATH**：`python` / `python3`
3. **用户配置**：`config/settings.ini` 中的 `python/customPath`

## 开发阶段（CLion / cmake-build-debug）

可将 Embeddable Python 解压到**任一**位置：

```
SCJdesign03 for python IDE/python/python.exe          ← 推荐（项目根）
SCJdesign03 for python IDE/runtime/python/python.exe
cmake-build-debug/python/python.exe                   ← 与 exe 同级
```

## 用户配置示例

`config/settings.ini`：

```ini
[python]
customPath=D:/Python312/python.exe
```

也可填写目录（会自动追加 `python.exe`）。

## Embeddable Python

若目录中存在 `python3xx.dll`，将自动设置 `PYTHONHOME` 并按内置方式隔离运行。
