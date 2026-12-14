# 12 位灰度图像与二进制转换

两次实验使用不同的样本。练习 6 的 DAT 没有文件头，不能直接作为固定尺寸的练习 7 输入。

| 实验 | 课程输入 | 已生成的结果 | 逐像素核对 |
| --- | --- | --- | --- |
| 6 图像到二进制 | 3072 × 10000 的 16 位灰度 TIFF | [test.dat](practice6/test.dat)，46,080,000 字节 | 30,720,000 个像素一致，灰度 501–4094 |
| 7 二进制到图像 | 每行 1500 字节，共 1000 行 | [test.tif](practice7/test.tif)，1000 × 1000 | 1,000,000 个像素一致，灰度 20–3344 |

TIFF 保留原始灰度值。按 16 位全范围显示时画面较暗，可在查看器中使用自动对比度。

## 运行

在 Windows x64 下打开本目录。将课程提供的练习 6 原图放在 `practice6/test.tif`，练习 7 原始数据放在 `practice7/test.dat`。这两份输入未随仓库发布。也可直接修改订单中的路径，支持绝对路径和相对于订单文件的路径。运行会覆盖订单指定的输出文件。

```powershell
.\bin\Practice6.exe .\practice6\order.xml
.\bin\Practice7.exe .\practice7\order.xml
```

两个程序共用同目录下的 CourseIO.dll。预编译版本使用 Visual Studio 2026、x64、Release，需安装相应的 Microsoft Visual C++ x64 运行库。成功返回 0，转换失败返回 1，参数错误返回 2。

## 原理与实现

按从左到右、从上到下的顺序，每两个 12 位灰度值组成三个字节。例如 0xABC 和 0xDEF 存成 AB CD EF。中间字节的高四位来自第一个像素的低四位，低四位来自第二个像素的高四位。

- [Practice6](src/practice6.cpp) 读取 16 位灰度图，检查像素是否成对且不超过 4095，再按上述顺序打包。
- [Practice7](src/practice7.cpp) 检查输入恰好为 1,500,000 字节，每三个字节还原两个 unsigned short，写入 16 位单通道 TIFF。
- [CourseIO](src/io.cpp) 使用 Windows 自带的 MSXML 6 和 WIC，导出订单与图像读写函数。订单字段沿用两份课程模板。

## 编译与验证

安装 Visual Studio 的 C++ 桌面开发组件和 Windows SDK。使用本机对应的 Visual Studio 生成器。

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
Copy-Item build/Release/*.exe,build/Release/*.dll bin
```

备好两份课程输入并运行转换后，可用 Python 复核。脚本将 DAT 展开成单个位，每 12 位按权重求和，与 TIFF 的每个像素比较。另测边界值、超范围值、奇数像素、错误文件长度和缺失订单字段。

```powershell
python -m pip install numpy pillow
python verify.py
```
