# NUML (New Ui Markup Language) Document dev.0.3

[B站视频链接](https://www.bilibili.com/video/BV1wECWzhE26/)

## 本版bug修复

1. 根的直接子`<timer>`无法工作
2. 渲染器只渲染`<window>`的直接子元素

## 本版新增功能

1. `<rectangle>`元素
2. `<text>`元素的`color`属性
3. `<timer>`元素的`Repeat`方法

## 语法

`<name attr="value"></name>`

1. `name`是一个非空字符串；
2. `attr`可选，也可以有多个；
3. 未知的`attr`和重复的`attr`均报错；
4. 标签必须成对匹配；
5. 目前暂不支持自闭合。

## 支持元素：

### `<numl>`

文档的根，没有属性，只能在根部出现，有且只有1个。

### `<window>`

#### 包含属性

|名称|默认值|
|-|-|
|`id`|无|
|`left`|`"0"`|
|`top`|`"0"`|
|`width`|`"0"`|
|`height`|`"0"`|
|`visible`|`"true"`|

#### 嵌套行为

嵌套的`<window>`表现为独立弹出的Owned窗口。其他元素嵌套`<window>`，其Owner为沿父边可追溯到的最晚的`<window>`。

### `<text>`

#### 包含属性

|名称|默认值|
|-|-|
|`id`|无|
|`left`|`"0"`|
|`top`|`"0"`|
|`width`|`"0"`|
|`height`|`"0"`|
|`visible`|`"true"`|
|`data`|`""`|
|`color`|`"#000000FF"`|

#### 嵌套行为

`<text>`支持嵌套，但是其子元素不受文本渲染器排版。子元素参照其相对定位。

### `<rectangle>`

#### 包含属性

|名称|默认值|
|-|-|
|`id`|无|
|`left`|`"0"`|
|`top`|`"0"`|
|`width`|`"0"`|
|`height`|`"0"`|
|`visible`|`"true"`|
|`color`|`"#FFFFFFFF"`|
|`border-width`|`"0"`|
|`border-color`|`"#000000FF"`|
|`border-radius`|`"0"`|

#### 嵌套行为

子元素参照其相对定位。

### `<timer>`

#### 包含属性

|名称|默认值|
|-|-|
|`id`|无|
|`interval`|`"0"`|

注：`interval`单位为ms。

#### 特殊方法：

```cpp
bool Start(std::function<void()> fn);
```

`fn`为回调，在计时器到期时执行，可为空。

```cpp
bool Repeat(int times, std::function<void()> fn);
```

`times`为执行次数，若为负数则无限循环。`fn`为回调，在计时器到期时执行，可为空。

#### 嵌套行为：

资源禁止嵌套。

## `Document`方法：

```cpp
NumlElement* GetElementById(const std::string&) const;

template<typename T>
T* GetElementById(const std::string& id) const;
```

这两个都是通过`id`查找元素，上面的返回基类指针，下面的通过`dynamic_cast`返回派生类指针，转换失败返回空指针。

## 注意事项

1. 使用时一定要检查空指针。
2. 请通过`Getter`和`Setter`来访问元素的属性，而不是通过成员访问。
3. 空`id`、`id`重复会报错。
4. 可能会出现填的尺寸和实际显示的尺寸不一样的情况，可能因为填的尺寸过于极端，操作系统通过`AdjustWindowRect`自动计算了窗口大小。
