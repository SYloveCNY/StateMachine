#include <iostream>
#include <string>
#include <cctype>
#include <cmath>



// 1. 按需求定义状态枚举（包含所有10个状态）
enum Status {
    START,    // 初始态
    SIGN,     // 数值符号态（+/-后，等待数字/小数点）
    INT,      // 整数态（有有效数字，无小数点）
    INT_SEP,  // 整数分隔符后态（'后，仅允许数字）
    DEC,      // 小数态（有小数点+小数数字）
    DEC_SEP,  // 小数分隔符后态（'后，仅允许数字）
    PURE_DEC, // 纯小数前缀态（仅.，无整数部分）
    EXP,      // 指数符态（e/E后，等待数字/符号）
    EXP_SIGN, // 指数符号态（e/E+后，等待数字）
    EXPDIG,   // 指数数字态（e/E后有有效数字）
    EXP_SEP,  // 指数分隔符后态（'后，仅允许数字）
    END,      // 解析成功态
    FAILED    // 解析失败态
};


// 3. 核心状态机函数：解析输入字符串，返回最终状态
long double parseFloatingNumber(const std::string& input, bool& success) {
    Status current = START; // 初始状态设为START

    // 所有数值计算变量（在状态机内定义，随扫描同步更新）
    long double value = 0.0L;   // 有效数字主体（如123.45e-6的12345）
    long decExp = 0;            // 小数位数（用于10^-decExp）
    long expVal = 0;            // 指数部分数值（如e-6的6）
    int numSign = 1;            // 数值整体符号（1正，-1负）
    int expSign = 1;            // 指数符号（1正，-1负）
    bool hasDecDigit = false;   // 小数部分是否有有效数字
    bool hasExpDigit = false;   // 指数部分是否有有效数字

    success = false;

    // 逐字符处理（i从0到inputLen，包含inputLen表示"字符串结束"）
    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i]; 

        // ========== 1. 数字字符处理 ==========
        if (std::isdigit(c)) {
            switch (current) {
            case START:
                value = c - '0';
                current = INT;
                break;
            case SIGN:
                value = c - '0';
                current = INT;
                break;
            case INT:
                value = value * 10 + (c - '0');
                current = INT;
                break;
            case INT_SEP:
                value = value * 10 + (c - '0');
                current = INT; // 分隔符后遇数字，回到INT
                break;
            case PURE_DEC:
                value = c - '0';
                decExp++;
                hasDecDigit = true;
                current = DEC;
                break;
            case DEC:
                value = value * 10 + (c - '0');
                decExp++;
                hasDecDigit = true;
                current = DEC;
                break;
            case DEC_SEP:
                value = value * 10 + (c - '0');
                decExp++;
                hasDecDigit = true;
                current = DEC; // 分隔符后遇数字，回到DEC
                break;
            case EXP:
                expVal = c - '0';
                hasExpDigit = true;
                current = EXPDIG;
                break;
            case EXP_SIGN:
                expVal = c - '0';
                hasExpDigit = true;
                current = EXPDIG;
                break;
            case EXPDIG:
                expVal = expVal * 10 + (c - '0');
                hasExpDigit = true;
                current = EXPDIG;
                break;
            case EXP_SEP:
                expVal = expVal * 10 + (c - '0');
                hasExpDigit = true;
                current = EXPDIG; // 分隔符后遇数字，回到EXPDIG
                break;
            default:
                current = FAILED;
                break;
            }
        }

        // ========== 2. 小数点处理 ==========
        else if (c == '.') {
            switch (current) {
            case START:
                current = PURE_DEC;
                break;
            case INT:
                current = DEC;
                break;
            case INT_SEP: // 整数分隔符后接小数点，非法
                current = FAILED;
                break;
            default:
                current = FAILED;
                break;
            }
        }

        // ========== 3. 指数符处理（e/E） ==========
        else if (c == 'e' || c == 'E') {
            switch (current) {
            case INT:
            case DEC:
                current = EXP;
                break;
            default:
                current = FAILED;
                break;
            }
        }

        // ========== 4. 正负号处理（+/-） ==========
        else if (c == '+' || c == '-') {
            switch (current) {
            case START:
                numSign = (c == '-') ? -1 : 1;
                current = SIGN;
                break;
            case EXP:
                expSign = (c == '-') ? -1 : 1;
                current = EXP_SIGN;
                break;
            default:
                current = FAILED;
                break;
            }
        }

        // ========== 5. 分隔符处理（'） ==========
        else if (c == '\'') {
            switch (current) {
            case INT:
                current = INT_SEP;
                break;
            case DEC:
                current = DEC_SEP;
                break;
            case EXPDIG:
                current = EXP_SEP;
                break;
            default:
                current = FAILED;
                break;
            }
        }

        // ========== 6. 其他非法字符处理 ==========
        else {
            current = FAILED;
        }

        if (current == FAILED) break;
    }

    // ========== 结束后状态校验 ==========
    if (current == INT || current == DEC || current == EXPDIG) {
        current = END;
    }
    else if (current == PURE_DEC && !hasDecDigit) { // 纯小数点（如“.”）非法
        current = FAILED;
    }
    else if (current == EXP || current == EXP_SIGN) { // 指数符/符号后无数字
        current = FAILED;
    }
    else if (current == INT_SEP || current == DEC_SEP || current == EXP_SEP) { // 分隔符结尾
        current = FAILED;
    }

    success = (current == END);

    // ========== 最终数值计算 ==========
    long double finalValue = 0.0L;
    if (success) {
        long totalExp = (expSign * expVal) - decExp; // 总指数 = 指数部分 - 小数部分
        finalValue = numSign * value * std::powl(10, totalExp);
    }

    return finalValue;
}

#define testParseFloatingNumber(x) \
{\
bool ret;\
long double v = parseFloatingNumber(#x, ret); \
std::cout << "验证正确格式， \"" #x "\": ";\
if (ret && std::fabs(v - x ## l) < 1e-12) \
  std::cout << "成功";\
else\
  std::cout << "失败";\
std::cout << std::endl;\
}

#define testParseFloatingNumberInvalid(x) \
{\
bool ret;\
parseFloatingNumber(x, ret); \
std::cout << "验证错误格式， \"" x "\": ";\
if (!ret) \
  std::cout << "成功";\
else\
  std::cout << "失败";\
std::cout << std::endl;\
}

int main() {
    // 合法用例：整数、小数、指数、分隔符
    testParseFloatingNumber(3.14);
    testParseFloatingNumber(-123.45e-6);
    testParseFloatingNumber(1'234.567);       // 整数分隔符
    testParseFloatingNumber(123.4'56e2);      // 小数+指数分隔符
    testParseFloatingNumber(123.456e1'23);    // 指数分隔符

    // 非法用例：空格、分隔符结尾、纯小数点、指数无数字
    testParseFloatingNumberInvalid("123 ");        // 空格
    testParseFloatingNumberInvalid("123'");        // 整数分隔符结尾
    testParseFloatingNumberInvalid(".");           // 纯小数点
    testParseFloatingNumberInvalid("e123");        // 无前置数值
    testParseFloatingNumberInvalid("123e");        // 指数无内容
    testParseFloatingNumberInvalid("123.4'");      // 小数分隔符结尾
    testParseFloatingNumberInvalid("123e'456");    // 指数分隔符开头

    return 0;
}
