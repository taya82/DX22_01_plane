# シーン描画の設計

作成日: 2026年10月2日

本書は、作成時点の実装に基づいて描画処理の責務と利用方法を説明する。ビルド・実行による検証は未完了。今回の変更では、SDK へのアクセス制限によりビルドが開始できていない。

## 1. 変更の目的

シーンからカメラ選択や描画処理を切り離し、描画の進行を `System::Scene::Render()` に集約する。

以前は、シーンの `Draw()` が GameObject を走査し、カメラの `Adapt()`、カリング、Renderer の `Draw()` を呼んでいた。この方式では、シーンがカメラや描画方法を知る必要があった。

移行後は、Game 側の Camera と Renderer が System 側のインターフェースを実装し、描画レジストリに登録する。System はそのインターフェースを通じて処理するため、GameObject や Game 固有の Layer を参照しない。

| 項目 | 変更前 | 現在 |
|---|---|---|
| 描画の進行 | Scene の `Draw()` | System の `Render()` |
| 描画対象の取得 | GameObjectContainer の走査 | シーン別の RenderRegistry |
| カメラの選択 | シーン内の指定・途中案では優先度比較 | 対象レイヤーを映す有効なカメラを選択 |
| 既定カメラ | GameScene が自動生成 | 必要な具体的シーンで生成 |
| シーンの役割 | 更新と描画 | オブジェクトの保持・更新・ライフサイクル管理 |

`Scene::Draw()`、`GameScene::Draw()`、`SceneManager::Draw()`、`SceneStack::DrawAll()` は現在の描画経路から削除した。GameScene のカメラ保持変数・選択処理・切り替え関数も削除している。

## 2. 依存方向と責務

以下の矢印は、ソースコード上の依存方向を表す。

```mermaid
flowchart LR
    GC[Game::Component::Camera] --> IC[System::Scene::IRenderCamera]
    GR[Game::Component::Renderer] --> IR[System::Scene::IRenderable]
    GC --> REG[System::Scene::RenderRegistry]
    GR --> REG
    SR[System::Scene::Render] --> REG
    SR --> IC
    SR --> IR
    SR --> SM[System::Scene::SceneManager]
    GL[Game::Core::ToRenderLayer] --> RL[System::Scene::RenderLayer]
```

System から Game への型依存は作らない。System からインターフェースの仮想関数を呼ぶと、実行時には Game 側の実装が動くが、System のコードが Game の具象型を知る必要はない。

| 担当 | 責務 |
|---|---|
| `GameScene` | GameObject の保持、初期化、更新、終了処理 |
| 具体的なシーン | 車・地面・カメラなど、必要な GameObject の生成と設定 |
| `SceneManager` / `SceneStack` | シーンの管理と、スタック順でのシーン参照 |
| System の Renderer | レイヤー順の決定、カメラ選択・適用、カリング、描画の呼び出し |
| `RenderRegistry` | シーンと描画対象の対応を非所有参照で保持 |
| Game の Camera | 視点の適用、描画対象レイヤー、有効状態、描画範囲の判定 |
| Game の Renderer | 所属レイヤーと描画範囲の提供、具体的な描画 |

## 3. インターフェースとレイヤー

System 側の定義は、役割ごとに3ファイルに分けている。

| ファイル | 定義 |
|---|---|
| `Engine/System/Scene/RenderLayer.h` | `RenderLayerId` と `RenderLayer { id, order }` |
| `Engine/System/Scene/IRenderCamera.h` | `IRenderCamera` |
| `Engine/System/Scene/IRenderable.h` | `IRenderable` |

### IRenderCamera

| 関数 | 意味 |
|---|---|
| `IsRenderEnabled()` | 現在、描画用カメラとして使用可能か |
| `IsTargetsRenderLayer(layer)` | 指定レイヤーを映すか |
| `Adapt()` | ビュー・射影などを描画処理へ適用する |
| `Intersects(bounds)` | 対象の描画範囲がカメラの範囲と交差するか |

### IRenderable

| 関数 | 意味 |
|---|---|
| `IsRenderEnabled()` | 現在、描画可能か |
| `GetRenderLayer()` | 所属レイヤーの ID と描画順を返す |
| `GetRenderBounds()` | ワールド空間の `Common::Math::Bounds` を返す |
| `Draw()` | 具体的な描画を実行する |

描画範囲は `Common::Math::Bounds` で受け渡す。各カメラは交差判定時に `DirectX::BoundingBox` に変換する。

### Layer の変換

Game の Layer は、`Engine/Game/Core/RenderLayer.h` の `ToRenderLayer()` で System 向けに変換する。

| Game の Layer | RenderLayerId | 描画順 order |
|---|---:|---:|
| DEFAULT | 0 | 0 |
| SYSTEM | 1 | 1 |
| WORLD_OBJECT | 2 | 2 |
| UI | 3 | 3 |

enum は `DEFAULT → SYSTEM → WORLD_OBJECT → UI` の順で定義し、ID と order の両方にその値を使う。UI は列挙順で最後になるため、`LAYER_MAX` を描画順に使う特別扱いは不要。`LAYER_MAX` はレイヤー数・範囲判定に使う。

SYSTEM はカメラなど、直接描画しない GameObject の所属先として使う。描画対象が登録されていなければ、描画するレイヤーとして収集されない。コンテナの更新も enum 順になるため、SYSTEM は WORLD_OBJECT より先に更新される。MainCamera の追従は LateUpdate で行い、全レイヤーの Update が終了した後に対象の位置を読む。将来、追従対象の位置を LateUpdate で変更する場合は、その前後関係も考慮する。

同じレイヤー ID には同じ order を返すこと。現在の収集処理は、そのレイヤーで最初に見つかった有効な描画対象の order を使用する。

カメラの GameObject が所属する Layer と、カメラが映す対象 Layer は別の設定である。例えば MainCamera 自体は SYSTEM に所属し、DEFAULT と WORLD_OBJECT を映す。

## 4. 1フレームの描画の流れ

```text
Game の描画処理
  System::Render::Begin()
  System::Scene::Render()
    SceneManager::ForEachScene()
      SceneStack::ForEachScene()  ─ スタックの下から上へ
        RenderScene(scene)
          RenderRegistry::GetEntries(scene)
          CollectLayers(entries)
          各レイヤーについて:
            SelectCamera(entries, layerId)
            使用カメラが変わったら Adapt()
            DrawLayer(layer, camera)
              IsRenderEnabled() と Intersects() を確認
              IRenderable::Draw()
  System::UI::Render()
  System::Render::End()
```

`CollectLayers()`、`SelectCamera()`、`DrawLayer()`、`RenderScene()` は、System 側の `Renderer.cpp` の無名名前空間に置く。外部から呼び出す入口は `Render()` である。

### 描画順のルール

- シーンはスタック順に描画する。Overlay により更新を停止した下のシーンも対象になる。
- シーンごとにカメラと描画対象を取得する。別シーンのカメラは使用しない。
- シーン内は order の昇順。同じ order の異なるレイヤーは ID の昇順になる。
- 同じレイヤー内は描画対象の登録順を維持する。
- カメラの適用状態はシーンごとにリセットする。同じシーンで連続して同じカメラを使う場合は `Adapt()` を省略する。

UI が最後になるのは各シーン内での順序であり、全シーンの UI をまとめて最後に描くわけではない。`System::UI::Render()` の ImGui 描画は、GameObject の UI レイヤー描画とは別の処理である。

`SceneManager::ForEachScene()` は visitor の実行中もマネージャーのロックを保持する。visitor 内でシーンスタックを変更する用途には使わない。

## 5. 登録・描画可能状態・解除

### 生成から描画開始まで

1. `AddGameObject()` がオブジェクトを生成待ちの配列へ追加する。
2. 呼び出し元が GameObject を `Initialize()` する。
3. 追加された Camera / Renderer の基底 `Initialize()` が、所属シーンと自身を RenderRegistry へ登録する。
4. 必要な GameObject を `Activation()` する。コンポーネント自体は `AddComponent()` 内で有効化される。
5. `GameObjectContainer::Refresh()` が正式な配列へ移し、`AddedToScene()` を呼ぶ。
6. `m_isInScene` が true となり、他の有効条件も満たせば描画対象になる。

登録と描画開始は同じタイミングではない。Camera / Renderer の `IsRenderEnabled()` は、次の条件を確認する。

- コンポーネントが削除予約されていない。
- コンポーネントと所有 GameObject が有効である。
- 所有 GameObject が存在し、削除予約されていない。
- 所有 GameObject がコンテナの正式な配列へ追加済みである。

`m_isInScene` は、生成待ちのオブジェクトがレジストリ経由で先に描画されることを防ぐために必要になる。現在は `AddedToScene()` で true、GameObject の `Finalize()` で false にする。コンテナは private メンバーを直接操作せず、`friend` も使わない。

### 終了と登録解除

Camera / Renderer は `Finalize()` で登録を解除し、デストラクタでも解除する。レジストリは同じ対象の重複登録を防ぎ、登録されていない対象の解除は何もしない。

`GameObjectContainer::Clear()` は、正式な配列と生成待ちの配列の両方を終了・破棄する。初回 Refresh 前にシーンを終了した場合も、生成待ちの登録を残さない。

コンポーネントの無効化では登録自体を削除しない。登録順を維持したまま `IsRenderEnabled()` で除外し、再度有効化すれば描画へ復帰できる。

## 6. 所有権と実行スレッド

GameObjectContainer が `unique_ptr` で GameObject を所有し、GameObject が `unique_ptr` で Component を所有する。RenderRegistry は所有権を持たない。

以下は `my::observer_ptr` で表している。

- 登録先のシーンと、登録されたカメラ・描画対象
- `RenderEntries` が返す参照一覧
- レイヤー内の描画対象一覧
- 選択したカメラと現在適用中のカメラ

`observer_ptr` は寿命を延長せず、破棄時に自動で null になる機能もない。破棄前の登録解除は引き続き必須である。登録関数の `T&` は、呼び出し時に有効な対象が必須であることを表している。

RenderRegistry 自体は排他制御を持たない。登録・解除・描画は、シーンの実行スレッドで行う。現在の非同期ロードはシーンを生成し、完了後の初期化は SceneManager の更新側で実行する。ワーカースレッドから描画コンポーネントを初期化・破棄する使い方は、この実装ではサポートしない。

## 7. カメラの設定と切り替え

### 描画対象の設定

カメラの GameObject の初期化などで、Camera コンポーネントに設定する。

```cpp
// camera は初期化済み Camera コンポーネントへの参照。
camera->RegisterTargetLayers({
    Game::Core::Layer::DEFAULT,
    Game::Core::Layer::WORLD_OBJECT
});
```

`RegisterTargetLayers()` は以前の設定を置き換える。空のリストを指定すると、どのレイヤーも映さなくなる。

現在の FreeRunScene は MainCamera と UICamera を生成する。GameScene は DefaultCamera を自動生成しない。自由カメラが必要な場合は、利用側で生成し、どちらの Camera を有効にするかを決める。

### 有効・無効による切り替え

```cpp
// currentCamera / nextCamera は、呼び出し元が保持する有効な参照。
if (Game::Component::Camera::Switch(currentCamera, nextCamera))
{
    currentCamera = nextCamera;
}
```

`Switch()` は切り替え先とその所有 GameObject を検証し、現在の Camera を無効化して、次の Camera を有効化する。失敗時は現在の状態を変更せず false を返す。現在のカメラに null を指定して初回の有効化に使うこともできる。

切り替えは Camera コンポーネントだけに作用する。GameObject 自体は有効なままなので、GameObject に実装した追従処理は継続できる。渡していない UICamera などには影響しない。

`Switch()` は、同じシーン・同じ対象レイヤーであることまでは検証しない。また、引数の observer_ptr は値渡しなので、呼び出し元の現在カメラの参照は上記のように更新する。

### 複数・未設定時の動作

| 状態 | 動作 |
|---|---|
| 対応する有効カメラが1台 | そのカメラを使用 |
| 対応する有効カメラが複数 | 登録順で最初の有効カメラを使用 |
| 対応する有効カメラがない | そのレイヤーを描画しない |

優先度比較と `ReportCameraConflicts()` はない。視点を使い分ける場合は、利用側で有効・無効を切り替える。

## 8. 拡張するときの変更箇所

| 追加・変更したい内容 | 主な変更箇所 |
|---|---|
| 新しいカメラの投影・カリング | Game の Camera 派生クラス |
| カメラの移動・追従・入力 | Game 側のカメラ GameObject や操作用コンポーネント |
| 新しい描画方法 | Game の Renderer 派生クラス |
| Game のレイヤーや描画順 | `Game/Core/Layer.h`、`Game/Core/RenderLayer.h` |
| レイヤー単位の描画手順 | `System/Scene/Renderer.cpp` |
| 描画対象の登録方法 | `System/Scene/RenderRegistry.h` / `.cpp` と登録元 |

Camera / Renderer の派生クラスで `Initialize()` や `Finalize()` をオーバーライドするときは、基底の処理も呼ぶ。シーンへの登録や解除を欠かさないためである。

現在の Game の Renderer は、所有 GameObject の Layer を Initialize 時に `m_ownerLayer` へ保存する。将来実行中のレイヤー変更を追加する場合は、このキャッシュの更新も設計する。

## 9. 確認状況と実行確認の観点

変更作業中に、System 側の描画コードから Game 層への include 依存がないこと、追加ファイルのプロジェクト登録、旧描画呼び出しの除去を静的に確認した。ビルド対象外の旧 StageScene などは、現在の描画経路に含めていない。

ビルド・実行時には、次を確認する。

- Title・Load・Result の UI と、FreeRun の3D・UIが表示される。
- 同一シーン内で UI が3Dの後に描かれる。
- Overlay の下のシーンも描かれ、別シーンのカメラが混ざらない。
- Camera の切り替えと、カメラ未設定時の描画省略が機能する。
- 無効・削除予約・生成待ちの対象が描かれない。
- シーン遷移、初回 Refresh 前の終了、コンポーネント削除で登録が残らない。

本書作成時点では、これらの実行確認が完了したことを示すものではない。
