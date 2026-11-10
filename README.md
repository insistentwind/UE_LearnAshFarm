# AshFarm

Developed with Unreal Engine 5

## 仓库内容

当前版本仅保存 C++ 源码、工程配置、源码插件和 `Data/` 下的 CSV 配置。
`Content/` 中的蓝图、地图、模型、材质等资源留在本地，不再上传。
`Binaries/`、`Intermediate/`、`Saved/`、`DerivedDataCache/` 和本地 IDE 状态也不上传。

新电脑克隆仓库后，需要另行恢复同一版本的 `Content/` 目录，才能正常使用原有蓝图和地图。
请单独备份资源目录；Git 不会保存或恢复今后的资源修改。
使用 Unreal Engine 5.8 生成工程文件并编译 `AshFarmEditor`；源码插件会一同编译。

历史提交仍含 Git LFS 资源。当前版本停止跟踪资源，不会自动清除 GitHub 上已有的 LFS 用量。
