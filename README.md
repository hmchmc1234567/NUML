# NUML (New Ui Markup Language) Document dev.0.2

[B站视频链接](https://www.bilibili.com/video/BV1fFkxz4E1B/?spm_id_from=333.1387.0.0)

## 语法
<name attr="value"></name>

1. name是一个非空字符串；
2. attr可选，也可以有多个；
3. 未知的attr和重复的attr均报错；
4. 标签必须成对匹配；
5. 目前暂不支持自闭合。

## 支持元素：
### <numl>
文档的根，没有属性，只能在根部出现，有且只有1个。

### <window>
#### 包含属性
|名称|默认值|
|-|-|
|id|无|
|left|"0"|
|top|"0"|
|width|"300"|
|height|"300"|
|visible|"true"|
#### 嵌套行为
嵌套的window表现为独立弹出的Owned窗口。其他元素嵌套window，其Owner为沿父边可追溯到的最晚的window。

### <text>
#### 包含属性
|名称|默认值|
|-|-|
|id|无|
|left|"0"|
|top|"0"|
|width|"300"|
|height|"300"|
|visible|"true"|
|data|""|
#### 嵌套行为
text支持嵌套，但是不受文本渲染器排版。

### <timer>
#### 包含属性
|名称|默认值|
|-|-|
|id|无|
|interval|"1000"|
注：interval单位为ms。
#### 特殊方法：
```cpp
bool Start(std::function<void()> fn);
```
fn为回调，在计时器到期时执行，可为空。
#### 嵌套行为：
资源禁止嵌套。

## Document方法：
```cpp
NumlElement* GetElementById(const std::string&) const;

template<typename T>
T* GetElementById(const std::string& id) const;
```
这两个都是通过id查找元素，上面的返回基类指针，下面的通过dynamic_cast返回派生类指针，转换失败返回空指针。

## 注意事项
1. 使用时一定要检查空指针。
2. 请通过Getter和Setter来访问元素的属性，而不是通过成员访问。
3. 空id、id重复会报错。
4. 可能会出现填的尺寸和实际显示的尺寸不一样的情况，可能因为填的尺寸过于极端，操作系统通过AdjustWindowRect自动计算了窗口大小。
