# Potreby

<p align="center"><strong>拥有 29 名格斗角色阵容的原生战术格斗游戏原型。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="in_game_character_archive.png" alt="Potreby 游戏内角色档案预览" width="100%"></p>

## 项目简介

Potreby 是面向 Linux x86_64 的 C++20/X11 格斗游戏项目。当前产品目标是 02-Current-Source/v0.4.0 中的原生游戏；历史原型和集成资料保持独立。

## 主要功能

- 29 名命名角色，以及原生角色档案和图集库。
- 版本化战斗数据、精灵图清单和资源验证。
- 60 Hz 战斗模拟契约。
- 可复现的 Linux 软件包与发布质量检查。

## 构建与测试

需要 CMake 3.20+、C++20 编译器、X11 与 libpng 开发头文件，以及 Python 3。

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## 当前状态

透明的 15 格战斗姿势图集对应新增的 15 名角色；原有 14 名角色使用肖像图集和矢量回退资源。Atlas Library 展示美术来源与动作片段契约，但并非所有动画片段都已制作完成。上方图片是角色档案预览，不代表动画覆盖已经完整。

**了解更多：**[精灵动画契约](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [角色阵容](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) · [发布版本](https://github.com/Ivan-VHS/Potreby/releases) · [许可证](LICENSE)
