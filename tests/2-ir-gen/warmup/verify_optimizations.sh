#!/bin/bash
# verify_optimizations.sh


echo "1. 编译测试文件..."
cminusfc test_opt.cminus -emit-llvm -o before.ll

echo "2. 应用所有优化..."
cminusfc test_opt.cminus -emit-llvm -O1 -o after.ll

echo "3. 分析优化结果..."

# 检查死代码删除
echo -e "\n=== 死代码删除验证 ==="
echo "优化前 alloca 指令数: $(grep -c "alloca" before.ll)"
echo "优化后 alloca 指令数: $(grep -c "alloca" after.ll)"
echo "优化前 store 指令数: $(grep -c "store" before.ll)"
echo "优化后 store 指令数: $(grep -c "store" after.ll)"

# 检查函数内联
echo -e "\n=== 函数内联验证 ==="
echo "优化前函数调用数: $(grep -c "call" before.ll)"
echo "优化后函数调用数: $(grep -c "call" after.ll)"
echo "优化前 add 函数定义: $(grep -c "define.*add" before.ll)"
echo "优化后 add 函数定义: $(grep -c "define.*add" after.ll)"

# 检查常量传播
echo -e "\n=== 常量传播验证 ==="
echo "优化前常量计算:"
grep -A2 -B2 "add.*1.*2" before.ll | head -5
echo "优化后常量计算:"
grep -A2 -B2 "=.*3" after.ll | head -5

echo -e "\n4. 验证程序行为一致性..."
cminusfc test_opt.cminus -o original
cminusfc test_opt.cminus -o optimized -O1

original_result=$(./original; echo $?)
optimized_result=$(./optimized; echo $?)

if [ "$original_result" = "$optimized_result" ]; then
    echo "✓ 程序行为一致: 返回值 $original_result"
else
    echo "✗ 程序行为不一致: 原始=$original_result, 优化后=$optimized_result"
fi

echo -e "\n5. 性能改进统计..."
before_instructions=$(grep -c "^[[:space:]]*[a-z]" before.ll)
after_instructions=$(grep -c "^[[:space:]]*[a-z]" after.ll)
reduction=$((before_instructions - after_instructions))
reduction_percent=$((reduction * 100 / before_instructions))

echo "优化前指令数: $before_instructions"
echo "优化后指令数: $after_instructions"
echo "指令减少: $reduction ($reduction_percent%)"

