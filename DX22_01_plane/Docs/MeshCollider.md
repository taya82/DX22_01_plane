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

描画側のMeshやMeshManagerには依存しません。
CollisionMeshはゲーム側のクラスを知る必要がなく、GetNativeMeshでobserver_ptrを返します。
呼び出し元は参照先をreleaseしません。PhysXのAPIへ渡す際だけget()で生ポインタを取り出します。
生成にはPhysicsManagerだけが作成できるPassKeyが必要です。

PhysicsManagerのメッシュ処理はPhysicsManager.cppにまとめています。
管理クラスは追加せず、読み込みとCookingをPhysicsManagerのAPIから呼び出します。
[MESH v1の読み込み](binary-mesh.md)と検証処理を描画と共有します。ファイルの読み込みは別々に行い、描画用の区画分割で衝突判定の三角形順が変わらないようにしています。

## シーンでの事前ロード

タイトルと走行シーンは `DrivingCourse::LoadGroundAssets` と `DrivingCourse::CreateGround` を共用します。
読み込み時と取得時には、同じパスと取り込み設定を指定します。

```cpp
const std::string GROUND_MODEL_PATH = "Assets/Model/Terrain/Desert.mesh";
constexpr System::Physics::CollisionMeshLoadOptions GROUND_COLLISION_OPTIONS {.unitScale = 0.01f};
```

1. `OnLoadAsync()` から `PreloadCollisionMesh` を呼びます。ワーカーで三角形データを読み込み、`PxCookTriangleMesh` でメモリに書き出します。生存中のメッシュがある場合は、そのまま共有します。
2. シーンの初期化中に `Ground::OnAwake` でKinematicなRigidbodyとMeshColliderを追加します。
3. `GetLoadedCollisionMesh` は登録済みのメッシュを返します。初回は指定したメッシュのCooking済みデータをゲームスレッドでPhysXに登録します。データがない場合や登録に失敗した場合は空のshared_ptrを返し、ファイルの読み込みやCookingは行いません。
4. 取得したメッシュをMeshColliderに設定します。取得や設定に失敗した場合、地形を必要とするシーンの初期化を中止します。

```cpp
auto collider = ground->FindComponent<Component::MeshCollider>();
auto mesh     = API::Physics().GetLoadedCollisionMesh(GROUND_MODEL_PATH, GROUND_COLLISION_OPTIONS);
if (!collider || !mesh || !collider->SetMesh(mesh))
{
    throw std::runtime_error("Failed to initialize ground collision");
}
```

`Common::AssetPreloadStore` がシーンの初期化完了までメッシュの強参照を保持します。
初期化後はMeshColliderがメッシュを保持します。ロード失敗・キャンセル時もタスク回収後に一時参照と未登録のデータを解放します。

`unitScale` はファイルの単位をゲームの単位へ変換する正の有限倍率です。
ノード変換の後、Cookingの前に適用します。`MeshCollider::SetScale` は配置ごとの拡縮で、Transformとは独立しています。
砂漠では取り込み時に0.01倍しているため、ColliderのScaleは初期値の1を使用します。

## 手続き生成

TriangleMeshDataのpositionsとindicesをゲーム単位で用意し、
`API::Physics().CreateCollisionMesh(data)`に渡します。
ノード階層は不要で、3つのインデックスを1つの三角形として扱います。
Createはキャッシュしないため、生成結果を必要なColliderへ共有してください。

## 動作と寿命

- 同期ロード用の `LoadCollisionMesh`、手続き生成、PhysXへの登録、Colliderへの設定は、Physics初期化後にゲームスレッドの物理シミュレーション外で行います。
- 初期ノード変換と複数ノードからのメッシュ参照を読み込み中に解決します。
- ボーン付きモデルは非対応です。ノードアニメーションやモーフには追従しません。
- 不正なインデックス、非有限の座標、空形状などは拒否します。
- キャッシュは弱参照です。絶対パスを文字列上で正規化し、パスとunitScaleが同じ生存中メッシュを共有します。
- Shapeは各Colliderが所有し、SetMesh失敗時は既存Shapeを維持します。
- 地形はKinematicなRigidbodyに接続します。Trigger化とDynamic化は受け付けません。
- Collider破棄時はShapeを外してからメッシュ参照を解放します。
- 外部で保持するCollisionMeshもPhysX終了前に解放してください。

ビルド・実行確認は行っていません。
