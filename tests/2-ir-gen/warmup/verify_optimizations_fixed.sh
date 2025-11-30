#!/bin/bash
# final_verify.sh

echo "=== 最终验证脚本 ==="

# 使用绝对简单的测试文件
cat > final_test.cminus << 'EOF'
int main() {
    int a;
    a = 1;
    return a;
}
EOF

echo "1. 测试编译器..."
./build/cminusfc final_test.cminus -emit-llvm -o test.ll

if [ ! -f "test.ll" ]; then
    echo "编译器测试失败，无法继续"
    exit 1
fi

echo "2. 编译器支持的分析..."
echo "支持的优化选项:"
cminusfc --help 2>&1 | grep -i "opt\|pass" || echo "无法获取优化选项"

echo "3. 完成"