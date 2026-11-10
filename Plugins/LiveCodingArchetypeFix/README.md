# Live Coding Archetype Fix

用于本工程使用的 Windows 安装版 UE **5.8.4 / CL 58902052**。

## 修复范围

已捕获的崩溃路径：

```text
FBlueprintCompileReinstancer::CacheArchetypes
  ForEachObjectWithOuter → CacheArchetype → GetArchetype
    UClass::CreateDefaultObject → UObjectHash.cpp:650
```

原实现的回调在 UObject 哈希表遍历期间查询 archetype，可能延迟创建 CDO，
从而向正在遍历的对象表插入对象并触发断言。

插件加载时校验引擎版本，从 UnrealEd DLL 导出表和 x64 展开表解析
`CacheArchetypes` 的实际地址范围，再将 UnrealEd 的
`ForEachObjectWithOuterBreakable` 内存导入项指向适配器。
适配器只对 **游戏线程上直接来自 CacheArchetypes 的调用**改用快照遍历：
先调用 `GetObjectsWithOuter` 收集对象，退出哈希表遍历后再执行回调。
快照中的对象通过强引用保留至回调结束。
其他调用仍转发给引擎原函数。过滤条件、嵌套选项和提前退出语义保持一致。

### 1.1：蓝图重编译时的反射链表死循环

2026-11-09 对卡死进程的只读线程检查确认：主线程在
`ValidateNodeVariableNames → FKismetNameValidator → GetFunctionNameList`
中循环，同一个 `UField` 的 `Next` 指针指向自身。
这与上面的 UObject 哈希表断言是两条不同的故障路径。

新增适配器替换 KismetCompiler 对 `ValidateNodeVariableNames` 和
`SetUpRuntimeReplicationData` 的内存导入项，在进入引擎遍历前检查相关类及父类的
`Children/Next` 链表。只有检测到循环才重新连接唯一节点，并从类自身的函数映射中
补回因循环而不可达的直接所属函数；已有函数对象、实现和签名保留。
健康链表不改写。两个导入项全部成功替换才算安装成功，退出时恢复原项。

它不改写磁盘上的引擎 DLL，也不修改可执行指令。模块退出时恢复原导入项。
Live Coding 和对象重新实例化继续启用，游戏打包不包含本 Editor 模块。

这是一项针对明确崩溃路径的安装版兼容措施，不能保证任意业务代码、
任意引擎更新或其他反射数据损坏都不会崩溃。切换引擎版本后插件会拒绝安装适配，
并在日志中报告 `inactive`，需要重新核对引擎实现和运行回归测试。

## 检查

编辑器启动日志应包含：

```text
LC_ARCHETYPE_FIX status=installed snapshot_calls=0
LC_REFLECTION_CYCLE_GUARD status=installed checks=0 cycles_repaired=0
```

编辑器控制台：

```text
AshFarm.LiveCodingFix.Status
AshFarm.LiveCodingFix.SelfTest
```

`snapshot_calls` 在相关蓝图重实例化后增加，说明实际引擎调用点经过适配。
SelfTest 覆盖回调中新建 UObject、嵌套对象、排除标记和提前退出。
还在临时蓝图类中主动构造自循环和双节点循环，经实际名称校验适配器修复，
检查三个函数均保留、函数映射不变，以及正常链表不被重复修改。
预期输出 `LC_REFLECTION_CYCLE_SELFTEST PASS functions=3`。

`Tests/live_coding_regression.py` 只允许在 `AshFarmFixTest_*` 隔离副本运行。
它连续新增/替换三组反射属性和函数，然后删除测试成员，每次执行真正的 Live Coding，
验证种植床和手压泵的原生 CDO、蓝图 CDO、关卡已有实例的属性值和反射函数返回值，
并要求保护调用计数增加。
测试不保存地图或蓝图；结果写入测试工程的 `Saved/ArchetypeFixRegression/result.json`。

2026-11-08 验证：四轮反射属性/函数热重载全部通过；每轮检查两个 CDO 和五个
关卡种植床；实际 `CacheArchetypes` 快照调用共 48 次。项目内证据位于
`Saved/Tests/LiveCodingArchetypeFix/20261108/result.json` 和同目录 `regression.log`。

2026-11-09 验证：自循环和双节点循环自测通过；种植床及手压泵共四轮真实
反射属性/函数热重载通过，每轮检查四个 CDO 和六个关卡实例。
实际快照调用 58 次，链表检查 825 次；其中两次修复来自主动注入的测试循环。
普通热重载中未检测到循环，不能据此声称已复现原始循环的生成过程。
证据位于 `Saved/Tests/LiveCodingArchetypeFix/20261109/`。

## 回滚

关闭编辑器，在 `.uproject` 的 `Plugins` 中将 `LiveCodingArchetypeFix`
设为 `Enabled: false`，然后重新启动。引擎安装目录无需恢复任何文件。
