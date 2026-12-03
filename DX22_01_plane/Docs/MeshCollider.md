# 地形用MeshCollider

## 構成

```text
モデルファイル
  → LoadTriangleMeshData（形状の読み込み、ノード変換、単位変換）
  → TriangleMeshData（頂点とインデックスだけ）
  → PhysicsManager（Cookingとキャッシュ）
  → CollisionMesh（PxTriangleMeshの所有）
  → MeshCollider（個別のShapeと剛体への接続）
```

描画側のMeshAssetやMeshManagerには依存しません。
CollisionMeshはゲーム側のクラスを知る必要がなく、GetNativeMeshでobserver_ptrを返します。
呼び出し元は参照先をreleaseしません。PhysXのAPIへ渡す際だけget()で生ポインタを取り出します。
生成にはPhysicsManagerだけが作成できるPassKeyが必要です。

PhysicsManagerのメッシュ処理はPhysicsManager.cppにまとめています。
管理クラスは追加せず、読み込みとCookingをPhysicsManagerのAPIから呼び出します。
描画ローダーは既存のままなので、同じファイルを描画にも使う場合は別々に読み込みます。

## 使用例

```cpp
#include "Engine/API/PhysicsManagerAPI.h"
#include "Engine/Game/Component/MeshCollider.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/System/Physics/CollisionMesh.h"

System::Physics::CollisionMeshLoadOptions options;
options.flip = true;
options.unitScale = 0.01f;

auto terrain = API::Physics().LoadCollisionMesh("Assets/Model/terrain/Desert.fbx", options);
if (!terrain)
{
    return;
}

auto rigidbody = AddComponent<Game::Component::Rigidbody>();
rigidbody->SetKinematic(true);

auto collider = AddComponent<Game::Component::MeshCollider>();
// 頂点は取り込み時にゲーム単位へ変換済み。Colliderは初期値のScale=1を使う。
if (!collider->SetMesh(terrain))
{
    return;
}
```

unitScaleはファイルの単位をゲームの単位へ変換する正の有限倍率です。
ノード変換の後、Cookingの前に適用します。キャッシュキーにも含めます。
MeshCollider::SetScaleは配置ごとの拡縮で、Transformとは独立しています。
描画の単位変換倍率を再びColliderに設定すると二重縮小になる点に注意してください。

## 手続き生成

TriangleMeshDataのpositionsとindicesをゲーム単位で用意し、
`API::Physics().CreateCollisionMesh(data)`に渡します。
ノード階層は不要で、3つのインデックスを1つの三角形として扱います。
Createはキャッシュしないため、生成結果を必要なColliderへ共有してください。

## 動作と寿命

- Physics初期化後、ゲームスレッドの物理シミュレーション外でロード・設定します。
- 初期ノード変換と複数ノードからのメッシュ参照を読み込み中に解決します。
- ボーン付きモデルは非対応です。ノードアニメーションやモーフには追従しません。
- 不正なインデックス、非有限の座標、空形状などは拒否します。
- Loadのキャッシュは弱参照です。同じパス・flip・unitScaleの生存中メッシュを共有します。
- Shapeは各Colliderが所有し、SetMesh失敗時は既存Shapeを維持します。
- 地形はKinematicなRigidbodyに接続します。Trigger化とDynamic化は受け付けません。
- Collider破棄時はShapeを外してからメッシュ参照を解放します。
- 外部で保持するCollisionMeshもPhysX終了前に解放してください。

ビルド・実行確認は行っていません。
