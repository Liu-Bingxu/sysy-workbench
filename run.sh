#!/usr/bin/env bash

# 定义第二个参数的可能值
second_opts=("-koopa" "-riscv")

# 定义第四个参数的可能值 (lv1 到 lv9)
fourth_opts=("lv1")
for i in $(seq 3 4); do
    fourth_opts+=("lv${i}")
done

# 去除 ANSI 转义序列的函数
strip_ansi() {
    sed -E 's/\x1B\[[0-9;]*[A-Za-z]//g' <<< "$1"
}

# 运行所有正交组合
for opt2 in "${second_opts[@]}"; do
    for opt4 in "${fourth_opts[@]}"; do
        echo "Running: python3 ./debug/autotest.py ${opt2} -s ${opt4} /root/compiler"
        # 运行命令并捕获所有输出
        output=$(python3 ./debug/autotest.py "${opt2}" -s "${opt4}" /root/compiler 2>&1)
        # 去除颜色控制字符
        clean_output=$(strip_ansi "$output")

        # 从清理后的输出中提取结果摘要行
        # 匹配 "PASSED (x/y)" 或 "WRONG ANSWER (x/y)"，可能前面还有空格
        result_line=$(echo "$clean_output" | grep -Eo '(PASSED|WRONG ANSWER)\s*\([0-9]+/[0-9]+\)' | tail -1)

        if [ -z "$result_line" ]; then
            echo "Error: No result summary found for ${opt2} ${opt4}."
            echo "Cleaned output (first 20 lines):"
            echo "$clean_output" | head -20
            exit 1
        fi

        # 检查是否为 WRONG ANSWER
        if [[ "$result_line" == *"WRONG ANSWER"* ]]; then
            echo "Test failed for ${opt2} ${opt4}."
            echo "Result: $result_line"
            echo "Full cleaned output:"
            echo "$clean_output"
            exit 1
        fi

        # 成功则显示结果
        echo "  -> $result_line"
    done
done

echo "All tests passed!"
exit 0
