# Kaskad — 入门指南

本指南介绍 K3 位置制系统和数学研究仓库的基本结构。

## 1. Kaskad 仓库包含什么

Kaskad 是一个数学研究仓库，用于追踪规范定义、假设、命题、证明义务、反例、计算实验和研究出版物之间的关系。Python 包是 K3 有限运算的精确参考实现；原生 C 工具和静态研究网站属于独立实现层。

## 2. 一分钟了解 K3

K3 位置制的基数为：

~~~text
B = 1000 = 10^3
~~~

有限 K3 整数由位置组表示，每组的规范系数范围为 0 到 999。分隔符 k 用于分隔位置组，不是乘号。规范位置表示所需的零组必须保留。

Python 包实现有限 K3 值的解析、格式化、规范化、精确整数运算、比较和序列化。有限测度 API 使用精确有理数运算。连续积分和浮点近似不属于该精确 API 的范围。

## 3. 安装 Python 参考包

需要 Python 3.11 或更高版本。

~~~sh
python -m pip install -e .
~~~

有限运算示例：

~~~python
from kaskad_k3 import add, parse_k3, format_k3

total = add("1k", "1")
value = parse_k3("1k1")

assert total == "1k1"
assert value == 1001
assert format_k3(value) == "1k1"
~~~

## 4. 预览研究网站

~~~sh
python -m http.server 8080 --directory site
~~~

打开 http://127.0.0.1:8080。网站只是展示层；规范定义和证明记录仍是权威来源。

## 5. 构建原生工具

需要 CMake 和受支持的 C 编译器。

~~~sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Python 包和原生工具是独立实现。原生构建通过并不能证明某个数学命题为真。

## 6. 正确理解研究证据

请区分定义、假设、带证明的定理、开放猜想、独立审查和有限计算。软件测试通过，只能说明实现通过了实际测试的案例，并不构成猜想的数学证明。证明草稿仅仅被写入仓库，也不代表它已经过独立审查。

请从 [Research Index](docs/INDEX.md)、[K3 canonical syntax](docs/K3_CANONICAL_SYNTAX.md)、[Claim Registry](docs/K3_CLAIM_REGISTRY.json)、[Counterexamples and Boundaries](docs/K3_COUNTEREXAMPLES_AND_BOUNDARIES.md) 和 [Scientific Documentation Standard](docs/SCIENTIFIC_MATHEMATICAL_DOCUMENTATION_STANDARD.md) 开始。

## 首次贡献检查清单

保留符号、零位置组、假设、来源和作者署名。新命题应关联明确的证明义务或反例记录；计算结果应记录精确输入和方法。
