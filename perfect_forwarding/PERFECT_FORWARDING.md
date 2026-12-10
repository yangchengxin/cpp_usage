# 万能引用与完美转发

> 完美转发 = **万能引用（`T&&`）** + **`std::forward<T>`**：
> 把实参的左右值属性（以及 const 限定）原样传递给下一层函数，
> 左值保持左值、右值保持右值，不多做一次拷贝。

本目录的 `main.cpp` 是本文所有结论的可运行版本，建议边跑边看输出。

---

## 1. 为什么需要完美转发

模板写「中间层」时（工厂函数、包装器、`emplace_back`、`std::thread`……），
我们希望参数**原封不动**地交给下层函数。

```cpp
template<typename T>
void wrapper(T&& arg) {
    consume(arg);          // arg 是具名变量 → 表达式是左值
}
```

问题来了：

- 传右值（临时对象）进来，`consume(arg)` 依然走 **拷贝构造**，移动语义失效；
- 想用 `consume(std::move(arg))` 补救？传左值时会把调用者的对象也移动走；
- 按值传参 `consume(Widget w)` 又要多一次拷贝。

完美转发就是解决这个问题的：**让 `wrapper` 对下一层完全透明**。

---

## 2. 前置知识：左值、右值与移动语义

| 值类别 | 名称 | 典型例子 | 特点 |
|--------|------|----------|------|
| lvalue | 左值 | 变量 `w`、`*ptr`、`arr[i]` | 有名字、可取地址、可反复使用 |
| prvalue | 纯右值 | 临时对象 `Widget{}`、字面量 `42` | 没有名字，只能用于初始化/传参 |
| xvalue | 将亡值 | `std::move(w)` 的结果 | 有身份但资源可被“窃取” |

三个必须记住的规则：

1. **类型 ≠ 值类别。** `Widget&&` 是类型，左值/右值是表达式的属性。
2. **具名的右值引用变量是左值。**
   ```cpp
   Widget&& rv = Widget();   // rv 的类型是 Widget&&，但 rv 这个表达式是左值
   consume(rv);              // 走拷贝！
   ```
3. **`std::move` 不移动任何东西**，它只是一个 `static_cast`：
   ```cpp
   template <class T>
   constexpr typename std::remove_reference<T>::type&& move(T&& t) noexcept {
       return static_cast<typename std::remove_reference<T>::type&&>(t);
   }
   ```
   真正的移动发生在**移动构造函数 / 移动赋值运算符**里。

`main.cpp` 的 `Widget` 用打印区分了这几种操作：

```cpp
struct Widget {
    Widget()              { std::cout << "  默认构造\n"; }
    Widget(const Widget&) { std::cout << "  拷贝构造\n"; }
    Widget(Widget&&) noexcept { std::cout << "  移动构造\n"; }
};
```

---

## 3. 万能引用（转发引用）

### 3.1 定义

形如 `T&&`，且 **`T` 是模板参数**（需要由实参推导），它就是万能引用（forwarding reference）：

```cpp
template<typename T>
void f(T&& x);          // 万能引用：既能绑左值，也能绑右值

auto&& y = expr;        // auto&& 也是万能引用
```

**不是**万能引用的常见情况：

| 写法 | 真实身份 | 原因 |
|------|----------|------|
| `void f(Widget&&)` | 右值引用 | `Widget` 是具体类型，不是推导出来的模板参数 |
| `void f(const T&&)` | 右值引用 | 带 `const`，只能绑右值 |
| `void f(std::vector<T>&&)` | 右值引用 | `T` 不在 `&&` 的直接前缀上，不可推导 |
| `f<Widget>(w)` | 右值引用 | 显式指定模板实参后不再推导，`Widget&&` 无法绑定左值 → **编译错误** |

### 3.2 推导规则

| 实参 | `T` 推导为 | 折叠后的形参类型 | 形参绑定到 |
|------|-----------|------------------|-----------|
| 左值 `Widget w` | `Widget&` | `Widget&` | 左值 |
| 右值 `Widget{}` | `Widget` | `Widget&&` | 右值 |
| `const Widget` 左值 | `const Widget&` | `const Widget&` | 左值（只读） |
| 具名的 `Widget&& rv` | `Widget&` | `Widget&` | 左值 |

关键点：**万能引用的形参永远是一个引用**，并且**左值优先**——
只要实参是左值，`T` 就会推导成左值引用类型。

---

## 4. 引用折叠（Reference Collapsing）

模板参数代入后可能出现「引用的引用」，编译器按以下规则折叠：

```
&  + &   →  &
&  + &&  →  &
&& + &   →  &
&& + &&  →  &&
```

一句话：**只有 `&& &&` 折叠为 `&&`，其余全是 `&`。**
（这也是为什么 `T&&` 被称作“近乎左值优先”的引用。）

```
实参是左值：T = Widget&  →  形参 Widget& &&  →  Widget&
实参是右值：T = Widget   →  形参 Widget&&    →  Widget&&
```

`main.cpp` 第 1 节用 `std::is_lvalue_reference<T>::value` 直接验证了这个推导结果。

---

## 5. `std::forward` 的实现原理

`std::forward<T>(x)` 的本质就是**按 `T` 决定怎么 `static_cast`**：

```cpp
// 标准库（简化版，C++14 起可用 remove_reference_t）
template <class T>
constexpr T&& forward(std::remove_reference_t<T>& t) noexcept {
    return static_cast<T&&>(t);          // 绑定左值：T 是 Widget& → 返回 Widget&（左值）
}

template <class T>
constexpr T&& forward(std::remove_reference_t<T>&& t) noexcept {
    static_assert(!std::is_lvalue_reference_v<T>,
                  "不能把右值转成左值");
    return static_cast<T&&>(t);          // 绑定右值：T 是 Widget → 返回 Widget&&（右值）
}
```

| 实参 | `T` | `std::forward<T>(x)` 的结果 |
|------|-----|-----------------------------|
| 左值 `w` | `Widget&` | `static_cast<Widget& &&>` = `Widget&` → **左值** |
| 右值 `Widget{}` | `Widget` | `static_cast<Widget&&>` = `Widget&&` → **右值** |
| `const Widget` 左值 | `const Widget&` | `const Widget&` → **const 左值** |

两个要点：

1. **`forward` 必须显式写模板实参**：`std::forward<T>(x)`，不能像 `move` 那样靠推导；
2. `forward<T>` 只有在 `T` 不是引用（即实参原本是右值）时才产生右值，
   而 `std::move` **无条件**产生右值——这就是二者根本区别。

---

## 6. 三种写法对比（本模块示例）

```cpp
// ① 不转发：右值在进入函数时就退化成左值
template<typename T>
void wrapper_bad(T&& arg) { consume(arg); }

// ② 误用 std::move：传入左值的调用者会被“掏空”
template<typename T>
void wrapper_move(T&& arg) { consume(std::move(arg)); }

// ③ 完美转发：左值拷贝、右值移动，完全透明
template<typename T>
void wrapper_good(T&& arg) { consume(std::forward<T>(arg)); }
```

| 调用 | `wrapper_bad` | `wrapper_move` | `wrapper_good` |
|------|---------------|----------------|----------------|
| `wrapper(x)`（左值） | 拷贝 | **移动（错误，偷走 x）** | 拷贝 |
| `wrapper(Widget{})`（右值） | **拷贝（丢失移动）** | 移动 | 移动 |
| `wrapper(std::move(x))` | 拷贝 | 移动 | 移动 |

结论：**中间层用 `std::forward`，只有明确要转移所有权时才用 `std::move`。**

---

## 7. 常见陷阱

1. **形参不是万能引用**：写成 `const T&`、`T`（按值）或具体类型 `Widget&&`，都转发不了。
2. **忘记 `forward` 的模板实参**：`std::forward(arg)` 编译不过，必须写 `std::forward<T>(arg)`。
3. **显式指定模板实参**：`wrapper_good<Widget>(w)` 会让 `T` 变成 `Widget`，
   形参 `Widget&&` 无法绑定左值，直接编译错误——万能引用依赖推导。
4. **同一参数只 forward 一次**：转发给一个“可能移动”的函数后，对象可能已被移走，
   再次使用/转发就是未定义行为。
5. **`std::move` 之后继续用原对象**：只能做赋值/析构，其他操作行为未定义。
6. **`const` 对象无法移动**：`const Widget&` 转发后仍是 `const` 左值，只能拷贝。
7. **注意 `noexcept`**：移动构造函数要标 `noexcept`，否则 `std::vector` 扩容等场景
   会退回拷贝（本模块 `Widget(Widget&&) noexcept`）。
8. **`auto&&` 也是万能引用**，常用于 `for (auto&& item : container)`，
   但它**不**会帮你把元素变成右值。
9. **初始化列表不能揣进万能引用**：
   ```cpp
   template<class T> void f(T&&);   // f({1, 2, 3}) 无法推导
   ```
   需要显式 `std::initializer_list` 重载。
10. **完美转发不是万能的**：它只保证值类别不变，
    不解决生命周期（悬垂引用）、不解决重载歧义。

---

## 8. 标准库中的应用

| 场景 | 用法 |
|------|------|
| `vector::emplace_back` | `emplace_back(Args&&... args)` + `forward<Args>(args)...` |
| `std::make_unique` / `make_shared` | 工厂函数把参数转发给 `T` 的构造函数 |
| `std::thread` | 参数包转发给线程函数 |
| `std::function` / `std::bind` | 存储可调用对象并转发调用参数 |
| `std::optional` / `std::pair` | 构造函数对参数做完美转发 |

本模块第 5 节用最小实现演示了 `emplace` 的套路：

```cpp
template<typename T, typename... Args>
T* emplace(Args&&... args) {
    return new T(std::forward<Args>(args)...);
}
```

- `emplace<Widget>(w)` → `Args = {Widget&}` → 拷贝构造
- `emplace<Widget>(Widget{})` → `Args = {Widget}` → 移动构造

---

## 9. 编译运行

```bash
mkdir build && cd build
cmake ..
cmake --build .
./perfect_forwarding/perfect_forwarding      # Windows: perfect_forwarding\perfect_forwarding.exe
```

预期输出（节选，关键看构造类型）：

```
========== 1. 万能引用推导 ==========
[左值实参]
  T = Widget&，形参是 左值引用
[右值实参]
  T = Widget，形参是 右值引用
[具名的右值引用变量] 仍然是左值
  T = Widget&，形参是 左值引用

========== 2. 反例：不转发，右值退化为左值 ==========
[传右值] 期望移动，但实际是拷贝
  默认构造
  拷贝构造          ← 右值属性丢失
  consume 收到对象

========== 3. 错误用法：改用 std::move ==========
[传左值] 左值也被移动了，调用者的 w 被掏空
  移动构造          ← 左值调用者的对象被偷走

========== 4. 正例：std::forward 完美转发 ==========
[传左值] 拷贝
  拷贝构造
[传右值] 移动
  移动构造          ← 完美转发

========== 5. 变参完美转发 ==========
[转发左值]
  emplace 转发 1 个实参
  拷贝构造
[转发右值]
  emplace 转发 1 个实参
  移动构造
[无参，默认构造]
  emplace 转发 0 个实参
  默认构造
```

---

## 10. 速查表

| 场景 | 推荐写法 |
|------|----------|
| 泛型中间层，需要原样转发 | `template<class T> void f(T&& x) { sink(std::forward<T>(x)); }` |
| 多参数转发 | `template<class... Args> void f(Args&&... args) { sink(std::forward<Args>(args)...); }` |
| 明确转移所有权，之后不再使用原对象 | `sink(std::move(x))` |
| 只读参数，不希望拷贝 | `const T&`（或 C++17 的 `std::string_view`） |
| 小对象按值语义 | 传值 `T t`，成员初始化时 `std::move(t)` |
| 成员初始化 | `member_(std::move(param))` |

> 记忆口诀：**「转发用 `T&&` + `forward<T>`，转移用 `move`，只读用 `const&`」**。

---

## 11. 参考资料

- [cppreference: Reference declaration（引用折叠）](https://en.cppreference.com/w/cpp/language/reference)
- [cppreference: std::forward](https://en.cppreference.com/w/cpp/utility/forward)
- [cppreference: std::move](https://en.cppreference.com/w/cpp/utility/move)
- 《Effective Modern C++》Item 23–30（万能引用、引用折叠、完美转发）
