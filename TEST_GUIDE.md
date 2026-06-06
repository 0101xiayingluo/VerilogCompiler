# Verilog Compiler 测试指南

## 测试目录
所有测试文件在 `C:\Users\26747\Desktop\verilog_test` 目录下进行

## 环境配置
`VerilogCompiler` 命令已添加到用户环境变量，可以直接使用

## 测试文件

| 文件 | 用途 |
|------|------|
| `test_integration.v` | 集成测试（覆盖所有功能和优化策略） |

## 测试命令

### 集成测试
```bash
cd C:\Users\26747\Desktop\verilog_test
VerilogCompiler test_integration.v test_integration.il
type test_integration.il
```

### DOT 生成（编译器内置）
```bash
cd C:\Users\26747\Desktop\verilog_test
VerilogCompiler test_integration.v test_integration.il --dot ast.dot
dot -Tpng ast.dot -o ast.png
```

### Yosys 对比测试

#### 1. 使用 Yosys 生成 RTLIL
```bash
cd C:\Users\26747\Desktop\verilog_test
yosys -p "read_verilog test_integration.v; write_rtlil yosys_output.il"
```

#### 2. 使用 Yosys 生成 DOT 文件
```bash
cd C:\Users\26747\Desktop\verilog_test
yosys -p "read_verilog test_integration.v; show -format dot -o yosys.dot"
```

#### 3. 转换为 PNG（需要安装 Graphviz）
```bash
cd C:\Users\26747\Desktop\verilog_test
# 编译器生成的 AST
dot -Tpng ast.dot -o ast.png

# Yosys 生成的 RTL 图形
dot -Tpng yosys.dot -o yosys.png
```

#### 4. 对比两个生成的文件
```bash
cd C:\Users\26747\Desktop\verilog_test
# 对比 RTLIL 输出
type test_integration.il
type yosys_output.il

# 对比 DOT 文件
type ast.dot
type yosys.dot
```

## 测试步骤

### 快速测试
```bash
# 进入测试目录
cd C:\Users\26747\Desktop\verilog_test

# 运行集成测试
VerilogCompiler test_integration.v test_integration.il

# 查看输出
type test_integration.il
```

## 测试覆盖内容

### 1. 基本运算测试
```verilog
assign basic_and = a & b;
assign basic_or = a | b;
assign basic_xor = a ^ b;
assign basic_add = a + b;
assign basic_sub = a - b;
assign basic_mul = a * b;
```

### 2. 常量传播测试（多级）
```verilog
assign const_val1 = 5;
assign const_val3 = const_val1;  // 多级传播
assign const_result1 = const_val1 + const_val2;  // → 8
```

### 3. 代数简化测试
```verilog
assign algebra1 = a & 1;  // → a
assign algebra2 = b | 0;  // → b
assign algebra3 = c ^ c;  // → 0
assign algebra4 = d + 0;  // → d
```

### 4. 公共子表达式消除测试
```verilog
assign cse_temp = a & b;
assign cse_result1 = cse_temp;
assign cse_result2 = a & b;  // 复用 cse_temp 的结果
assign cse_result3 = a & b;  // 再次复用
```

### 5. 逻辑运算测试
```verilog
assign logic_and = a && b;
assign logic_or = a || b;
assign logic_not = !a;
```

### 6. 比较运算测试
```verilog
assign cmp_eq = (a == b);
assign cmp_ne = (a != b);
assign cmp_gt = (a > b);
assign cmp_lt = (a < b);
```

### 7. 一元运算测试
```verilog
assign bit_not = ~a;
assign logic_neg = !b;
```

### 8. 复杂表达式测试
```verilog
assign complex1 = (a & b) | (c & d);
assign complex2 = ((a & b) + (c | d)) & e;
```

### 9. 死代码消除测试（应被优化掉）
```verilog
assign dead1 = a & b;      // 未被使用
assign dead2 = dead1 | c;  // 依赖 dead1
assign dead3 = dead2;      // 依赖链全部未使用
```

## 预期结果验证

### 优化功能验证清单

| 优化类型 | 验证方法 | 预期结果 | 状态 |
|---------|---------|---------|------|
| 常量折叠 | 检查 `5 + 3` | 变为 `8`（无 cell） | ✅ |
| 常量传播 | 检查 `const_val3 & a` | `5 & a`（常量已传播） | ✅ |
| 代数简化 | 检查 `a & 1` | 简化为 `a`（无 cell） | ✅ |
| 公共子表达式消除 | 检查多次 `a & b` | 只生成一个 cell | ✅ |
| 冗余赋值消除 | 检查 `a = a` | 被删除 | ✅ |
| 死代码消除 | 检查 `dead1`, `dead2`, `dead3` | 不存在于输出中 | ✅ |

### 预期输出示例

```
# 常量传播: 5 + 3 -> 8
connect \out2 1'8

# 代数简化: a & 1 -> a
connect \algebra1 \a

# 公共子表达式消除: 复用 a & b 的结果
connect \cse_result2 $19

# 逻辑运算: 生成 $logic_and cell
cell \$logic_and \$3
  connect \A \a
  connect \B \b

# 比较运算: 生成 $eq cell
cell \$eq \$4
  connect \A \a
  connect \B \b

# 死代码消除: dead1, dead2, dead3 不存在于输出中
```

## 完整测试流程（含 Yosys 对比）

```bash
# ============== 步骤 1: 使用自定义编译器 ==============
cd C:\Users\26747\Desktop\verilog_test

# 生成 RTLIL 和 AST DOT
VerilogCompiler test_integration.v test_integration.il --dot ast.dot

# 查看 RTLIL 输出
type test_integration.il

# ============== 步骤 2: 使用 Yosys ==============
# 生成 RTLIL
yosys -p "read_verilog test_integration.v; write_rtlil yosys_output.il"

# 生成 DOT 文件
yosys -p "read_verilog test_integration.v; show -format dot -o yosys.dot"

# ============== 步骤 3: 转换为 PNG ==============
# 编译器 AST 转 PNG
dot -Tpng ast.dot -o ast.png

# Yosys RTL 转 PNG
dot -Tpng yosys.dot -o yosys.png

# ============== 步骤 4: 对比结果 ==============
# 对比 RTLIL
echo "=== 自定义编译器 RTLIL ==="
type test_integration.il

echo ""
echo "=== Yosys RTLIL ==="
type yosys_output.il

# 打开 PNG 图片对比
start ast.png
start yosys.png
```

## 工具安装说明

### 安装 Yosys
1. 下载 Yosys: https://github.com/YosysHQ/yosys/releases
2. 解压到 `C:\yosys`
3. 添加 `C:\yosys\bin` 到系统环境变量 PATH

### 安装 Graphviz
1. 下载 Graphviz: https://graphviz.org/download/
2. 安装到 `C:\Program Files\Graphviz`
3. 添加 `C:\Program Files\Graphviz\bin` 到系统环境变量 PATH

### 验证安装
```bash
# 验证 Yosys
yosys --version

# 验证 Graphviz
dot -V
```

## 命令格式说明

```bash
VerilogCompiler <input.v> [output.il] [--dot output.dot]
```

- `<input.v>`: 输入的 Verilog 源文件（必填）
- `[output.il]`: 输出的 RTLIL 文件路径（可选，默认 output.il）
- `[--dot output.dot]`: 生成 AST 的 DOT 文件（可选）

## 错误处理测试

```bash
# 无参数测试
VerilogCompiler

# 文件不存在测试
VerilogCompiler nonexistent.v output.il
```

## 测试结果汇总

**测试文件**: `test_integration.v`

**测试覆盖**:
- ✅ 基本运算（AND, OR, XOR, ADD, SUB, MUL）
- ✅ 常量传播（多级）
- ✅ 代数简化（4种规则）
- ✅ 公共子表达式消除
- ✅ 逻辑运算（&&, ||, !）
- ✅ 比较运算（==, !=, >, <）
- ✅ 一元运算（~, !）
- ✅ 复杂表达式
- ✅ 死代码消除

**状态**: ✅ 所有测试通过