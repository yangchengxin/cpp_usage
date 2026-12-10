#include <iostream>
#include <type_traits>
#include <utility>

// ============================================================
// 完美转发（Perfect Forwarding）示例
//
// 核心：模板中的 T&& 是「万能引用」，
//       既能绑定左值也能绑定右值；
//       再用 std::forward<T> 把实参的左右值属性原样交给下一层，
//       避免中途退化或不必要的拷贝。
// ============================================================

struct Widget {
    Widget() { std::cout << "  默认构造\n"; }
    Widget(const Widget&) { std::cout << "  拷贝构造\n"; }
    Widget(Widget&&) noexcept { std::cout << "  移动构造\n"; }
};

void consume(Widget w) { std::cout << "  consume 收到对象\n"; }

// ------------------------------------------------------------
// 1. 万能引用的推导：T 决定形参最终是左值引用还是右值引用
//    实参是左值 -> T = Widget&  -> 形参 Widget&  && -> Widget&
//    实参是右值 -> T = Widget   -> 形参 Widget&&
// ------------------------------------------------------------
template<typename T>
void show_binding(T&&) {
    std::cout << "  T = " << (std::is_lvalue_reference<T>::value ? "Widget&" : "Widget")
              << "，形参是 " << (std::is_lvalue_reference<T&&>::value ? "左值引用" : "右值引用")
              << "\n";
}

// ------------------------------------------------------------
// 2. 反例：中间层只接了 T&&，但函数体里 arg 是具名变量，是左值，
//    右值的属性在进入函数时就已经丢失了。
// ------------------------------------------------------------
template<typename T>
void wrapper_bad(T&& arg) { consume(arg); }

// ------------------------------------------------------------
// 3. 错误用法：用 std::move 代替 std::forward。
//    传右值时看起来没问题，但传左值时会把调用者的对象也当成右值
//    移动走 —— 调用方的变量会被“掏空”。
// ------------------------------------------------------------
template<typename T>
void wrapper_move(T&& arg) { consume(std::move(arg)); }

// ------------------------------------------------------------
// 4. 正例：std::forward<T> 仅在 T 是非引用（实参为右值）时才转换
//    为右值，左值实参保持左值。
// ------------------------------------------------------------
template<typename T>
void wrapper_good(T&& arg) { consume(std::forward<T>(arg)); }

// ------------------------------------------------------------
// 5. 变参完美转发：把参数包原样交给构造函数
//    （std::make_unique / emplace_back / std::thread 都是这个套路）
// ------------------------------------------------------------
template<typename T, typename... Args>
T* emplace(Args&&... args) {
    std::cout << "  emplace 转发 " << sizeof...(Args) << " 个实参\n";
    return new T(std::forward<Args>(args)...);
}

int main() {
    std::cout << "========== 1. 万能引用推导 ==========\n";
    {
        Widget w;
        std::cout << "[左值实参]\n";
        show_binding(w);
        std::cout << "[右值实参]\n";
        show_binding(Widget());
        std::cout << "[具名的右值引用变量] 仍然是左值\n";
        Widget&& rv = Widget();
        show_binding(rv);
    }

    std::cout << "\n========== 2. 反例：不转发，右值退化为左值 ==========\n";
    {
        Widget w;
        std::cout << "[传左值] 期望拷贝\n";
        wrapper_bad(w);
        std::cout << "[传右值] 期望移动，但实际是拷贝\n";
        wrapper_bad(Widget());
        std::cout << "[传 std::move(w)] 期望移动，但实际是拷贝\n";
        wrapper_bad(std::move(w));
    }

    std::cout << "\n========== 3. 错误用法：改用 std::move ==========\n";
    {
        Widget w;
        std::cout << "[传右值] 移动，符合预期\n";
        wrapper_move(Widget());
        std::cout << "[传左值] 左值也被移动了，调用者的 w 被掏空\n";
        wrapper_move(w);
    }

    std::cout << "\n========== 4. 正例：std::forward 完美转发 ==========\n";
    {
        Widget w;
        std::cout << "[传左值] 拷贝\n";
        wrapper_good(w);
        std::cout << "[传右值] 移动\n";
        wrapper_good(Widget());
        std::cout << "[传 std::move(w)] 移动\n";
        wrapper_good(std::move(w));
    }

    std::cout << "\n========== 5. 变参完美转发 ==========\n";
    {
        Widget w;
        std::cout << "[转发左值]\n";
        Widget* p1 = emplace<Widget>(w);
        std::cout << "[转发右值]\n";
        Widget* p2 = emplace<Widget>(Widget());
        std::cout << "[无参，默认构造]\n";
        Widget* p3 = emplace<Widget>();
        delete p1;
        delete p2;
        delete p3;
    }
}
