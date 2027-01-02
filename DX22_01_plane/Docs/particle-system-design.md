# パーティクルの設計と車輪の砂煙

車が砂地で急発進すると、接地している車輪から一斉に砂が跳ねます。車がその場を離れても、砂煙は巻き上がった位置から広がり、やがて消えます。

この動きを作るために、**車両が発生のタイミングと場所を決め、粒子の生成・更新・描画は汎用コンポーネントが担当します。** 走行・急発進・着地の違いは、同じ発生処理に渡す設定と接地情報で表現します。

## 1. クラスの責務と依存方向

矢印は、呼び出す側から参照先へ向いています。たとえば `ParticleRenderer` が `ParticleSystem` から粒子を読み取るため、図の矢印は描画側から更新側へ向きます。

```mermaid
flowchart LR
    Audio[CarAudio] -->|発進・着地の判定を読む| CarFX[CarEffect]
    CarFX -->|接地点を取得| Suspension[Suspension]
    CarFX -->|設定・発生点・個数を渡す| Emitter[ParticleEmitter]
    Emitter -->|粒子を追加| System[ParticleSystem]
    Renderer[ParticleRenderer] -->|生存中の粒子を読む| System
```

| クラス | 基底クラス | 担当する処理と保持する状態 |
|---|---|---|
| [CarEffect](../Engine/Game/Component/CarEffect.cpp) | `CarComponent` | 接地・車速・空転・滞空時間から演出を選びます。前回の接地点と発生数の端数は車輪ごとに、発進演出の再生状態は車両ごとに保持します。 |
| [ParticleEmitter](../Engine/Game/Component/ParticleEmitter.cpp) | `Component` | 発生形状と数値範囲から初期値を決め、発生点の座標系からワールド座標へ変換します。自動再生の時間も管理します。 |
| [ParticleSystem](../Engine/Game/Component/ParticleSystem.cpp) | `Component` | 粒子を発生順に保持し、固定更新で位置・速度・半径・色を更新します。寿命に達した粒子を取り除きます。 |
| [ParticleRenderer](../Engine/Game/Component/ParticleRenderer.cpp) | `Renderer` | シェーダーとマテリアルを保持し、粒子をカメラに向く板としてまとめて描画します。 |

車両固有の判定を `CarEffect` に集めたことで、汎用の 3 コンポーネントは車両、車輪、地形のクラスを参照せずに動作します。たとえば着地時の砂の量を変えるなら発生設定を、着地と判定する滞空時間を変えるなら `CarEffect` を調整します。

## 2. 設定・発生点・粒子の違い

| データ | いつ決まるか | 具体例 |
|---|---|---|
| [ParticleEffect](../Engine/Game/Data/ParticleEffect.h) | エフェクトの種類ごと | 着地時に 10 個を放射状に出し、0.70〜0.95 秒で消す |
| [ParticleSpawn](../Engine/Game/Data/Particle.h) | 発生を指示するたび | 今回の接地点、路面の法線、前方向、滞空時間から求めた強さ |
| [Particle](../Engine/Game/Data/Particle.h) | 1 個生成するたび | 抽選した寿命と初速度、現在の位置・経過時間・半径・色 |

### ParticleEffect の内訳

| メンバー | 型 | 設定する内容 |
|---|---|---|
| `emitter` | `ParticleEmitterSettings` | 形状、毎秒の発生数、開始時の個数、再生時間、ループ、初速度・半径・寿命・回転角の範囲 |
| `simulation` | `ParticleSimulationSettings` | 重力、減衰、発生直後の膨張、寿命に応じた大きさ・色・不透明度の変化 |
| `render` | `ParticleRenderSettings` | テクスチャ、頂点・ピクセルシェーダーのパス、アルファ・加算・減算の合成方法 |

`EmissionShape` は点・球・ボックス・円錐・円周の 5 種類です。`FloatRange` の上下限を揃えると固定値になります。`duration` は 1 周期の再生時間、`lifetime` は各粒子が生きる秒数です。`fadeIn` と `fadeOut` は寿命に対する割合で指定します。

`ParticleSpawn::strength` は 0〜1 の範囲で使います。`ParticleEmitter` が `atMinStrength` と `atMaxStrength` の補正量を線形補間し、半径・初速度・寿命に反映します。走行中は車速、着地時は滞空時間を同じ入力に変換できるため、粒子側には車速の単位や着地条件が入りません。

## 3. 車両への組み込みと更新順

### 読み込みから初期化まで

1. [DrivingCourse](../Engine/Game/Scene/DrivingCourse.cpp) と [TitleScene](../engine/game/scene/TitleScene.cpp) は、[CarEffectAssets::Preload()](../Engine/Game/Scene/CarEffectAssets.h) で 3 種類の描画設定から重複を除き、必要なテクスチャとシェーダーを事前に読み込みます。
2. [Car::InitializeEffects()](../engine/game/object/Car.cpp) が車両ごとに 1 つの `ParticleSystem` を追加し、その参照を `ParticleRenderer` と `ParticleEmitter` に渡します。`CarEffect` にはエミッターを渡します。
3. `Car::ApplyParticleEffects()` が各描画設定を `ParticleRenderer::Prepare()` に渡します。すべて準備できた時点で `CarEffect::SetEffects()` が 3 種類のエフェクトをまとめて切り替えます。
4. シーンが `CarEffect::SetGroundBody()` に砂地の剛体を渡します。[Suspension::FindTreadContactCentre()](../engine/game/component/Suspension.cpp) は指定した剛体への接地を確認し、タイヤ中心を接地面に投影した位置を返します。

### 急発進したときの 1 ステップ

[GameObject::FixedUpdate()](../engine/game/object/GameObject.cpp) は、コンポーネントを追加順に呼びます。固定更新は [1/120 秒刻み](../engine/utility/Timer.h) です。次の順序には、発生直後の見た目と効果音を揃える意味があります。

1. `Suspension` が各輪の接地状態を更新します。`ParticleSystem` は前のステップまでに発生した粒子を進め、寿命を迎えた粒子の枠を空けます。
2. `CarEffect` が急発進を検出し、`ParticleEmitter::Playback::Advance()` を車両全体で 1 回だけ呼びます。ここで求めた個数を各輪で共有するので、車輪の数にかかわらず同じ速さで再生時間が進みます。
3. `CarEffect` が接地している各輪について `Emit()` を呼びます。開始時は 1 輪 24 個なので、4 輪すべてが砂地に接地していれば合計 96 個を要求します。`AddParticle()` は経過時間 0 の半径と色をその場で計算します。
4. [CarAudio](../Engine/Game/Component/CarAudio.cpp) は同じステップの `IsLaunchBurst()` と `IsLandingBurst()` を読みます。音の判定は車両単位なので、4 輪分の発生で同じ音を 4 回鳴らすことはありません。タイトルでは空転の最終ステップに発進音を合わせます。

[システム層の Renderer](../Engine/System/Scene/Renderer.cpp) がカメラを選んで描画を呼び出します。1 フレーム内に複数の固定更新がある場合、先のステップで生まれた粒子は次のステップから移動します。

## 4. 走行・急発進・着地の使い分け

既定値は [CarParticleEffects.cpp](../Engine/Game/Data/CarParticleEffects.cpp)、発生条件は [CarEffect.cpp](../Engine/Game/Component/CarEffect.cpp) にあります。表の個数は 1 輪あたりの要求数です。

| 場面 | 発生条件と位置 | 発生方法 |
|---|---|---|
| 走行 `driving` | 砂地への接地が続く車輪のトレッド中央。接地点の水平移動量を使うので、後退や横滑りにも追従します。 | `Box` で左右に散らし、速度に応じて最大 48 個/秒。端数は車輪ごとに繰り越します。 |
| 急発進 `launch` | 駆動中、直前の車速が 20 m/s 以下で、平滑化した加速度が 3 m/s² 以上になると発生します。タイトルの空転中は加速度の条件を省きます。 | `Box` から駆動方向の後ろへ最初に 24 個。その後も駆動と接地が続くと、1.5 秒間に 32 個を追加します。 |
| 着地 `landing` | 全輪が 0.15 秒以上浮いた後の最初の接地ステップで、該当する車輪の衝突位置を使います。 | `Ring` で開始角を抽選し、路面に沿って 10 個を等間隔に射出します。滞空時間 1 秒で半径と速度の倍率が最大 1.65 倍になります。 |

走行中は車速 3.6 km/h（1 m/s）から 240 km/h までを強さ 0〜1 に換算します。強さを `s` とすると、1 輪の発生頻度は `48 × s × (0.5 + 0.5 × s)` 個/秒です。強さが半分のときは 18 個/秒となり、高速になるほど発生数が大きく増えます。

急発進の再生中は新しい噴き上げを開始しません。駆動を続けている場合は、再生終了後に加速度が 0.8 m/s² 以下まで下がり、空転が収まると次の急発進を受け付けます。

通常は全輪が地面を離れたときから滞空時間を計ります。空中から始まる演出では `BeginInitialFall()` で計測を開始します。最初の接地ステップで滞空時間をリセットするため、後輪が遅れて接地しても着地演出を繰り返しません。

車体を再配置すると、`OnVehicleReset()` が接地・滞空・発進の履歴を消します。すでに舞っている砂煙はワールド座標で寿命まで残ります。`ParticleSystem` 自体を無効化した場合は、保持している粒子をすべて消します。

## 5. 描画順と粒子数の上限

[ParticleRenderer](../Engine/Game/Component/ParticleRenderer.cpp) は `WORLD_EFFECT` レイヤーで、深度を読み取り専用にして描画します。車両が画面外に出ても後方の砂煙が見えるように、所有者の位置を基準にした視錐台カリングを無効にしています。

| 上限 | 適用範囲 | 上限に達したとき |
|---|---|---|
| [ParticleSystem](../Engine/Game/Component/ParticleSystem.h) の既定容量 256 個 | 車両 1 台の全車輪・全エフェクトで共有する生存数 | 既存の粒子を残し、空きに収まらない分の生成を打ち切ります。 |
| `ParticleRenderer` の `BATCH_SIZE` 256 個 | 1 回の `DrawInstanced()` で渡せる個数 | 続きは次の描画命令に分けます。 |

半透明の重なり順を保つため、発生順を維持して描画設定が連続する範囲だけをまとめます。たとえば設定が A・B・A の順に並ぶと 3 回に分かれます。現在の砂煙は 3 種類とも同じ描画設定なので、異なる場面の粒子を一緒に描けます。

[ParticleCommon.hlsl](../Assets/Shader/Common/ParticleCommon.hlsl) が中心・半径・回転・色からカメラを向く板を作ります。[VS_Particle.hlsl](../Assets/Shader/VS/VS_Particle.hlsl) が汎用の頂点シェーダーです。砂煙用の [VS_SandDust.hlsl](../Assets/Shader/vs/VS_SandDust.hlsl) は共通処理の結果に太陽の逆光と雲の影響を加えます。

[プロファイラー](performance-profiler.md) の計測項目は `Car` が描画側に渡します。`SandDust` は GPU の描画時間、`Dust` は描画した粒子数です。容量のために生成されなかった粒子や、描画リソースが未準備で描けなかった粒子は `Dust` に含まれません。

## 6. エフェクトを追加・調整する

### 新しい発生元を作る

汎用コンポーネントを使う場合は、所有者に `ParticleSystem` を先に追加し、同じシステムを `ParticleRenderer` と `ParticleEmitter` のコンストラクターに渡します。描画に使うアセットはシーンの読み込み時に用意します。`ParticleRenderer::Prepare()` は読み込み済みのアセットから描画リソースを作成するため、初期化時に戻り値を確認してから再生します。

初速度を設定するときは、発生点の横方向を X、法線方向を Y、前方向を Z として扱います。車輪の砂煙は路面の法線を Y に使うため、斜面でも砂を路面に沿って蹴り出せます。

発生する場所とタイミングに合わせて、[ParticleEmitter](../Engine/Game/Component/ParticleEmitter.h) の呼び出し方を選びます。

| 使い方 | 呼び出し方 | 発生数の決め方 |
|---|---|---|
| 所有者に追従して発生 | `SetEffect(effect)` → `Play()` | 固定更新ごとに所有者の位置と姿勢を取得し、設定したバースト数・発生頻度・期間・ループを使います。`Stop()` で新たな発生を止めます。 |
| 衝突位置などからその場で発生 | `Emit(effect, spawn, count)` | 呼び出し側が今回の個数を渡します。必要に応じて `Accumulate()` で端数を保持したり、`Playback` で複数の発生点のタイミングを揃えたりできます。 |

車輪の砂煙は後者を使います。`Emit()` は 1 回の発生だけを担当します。`duration` や `loop` を指定しても自動再生は始まりません。

### 着地の粒子だけを増やす例

次の例では、車両に適用中の設定を取得し、着地の設定だけをコピーして 1 輪 16 個に変更します。描画アセットは変更しないため、準備済みのリソースを再利用できます。

```cpp
#include <memory>

#include "Engine/Game/Component/CarEffect.h"
#include "Engine/Game/Object/Car.h"

bool IncreaseLandingDust(Game::Object::Car& car)
{
    const auto effect = car.FindComponent<Game::Component::CarEffect>();
    if (!effect || !effect->GetEffects().IsValid())
    {
        return false;
    }

    auto effects = effect->GetEffects();
    auto landing = *effects.landing;

    landing.emitter.burstCount = 16;
    effects.landing            = std::make_shared<const Game::Data::ParticleEffect>(landing);

    return car.ApplyParticleEffects(effects);
}
```

各粒子は発生時の設定を `std::shared_ptr<const ParticleEffect>` で保持します。この例で変更した個数は次の着地から有効になり、発生済みの粒子は元の設定で更新を続けます。発進用の設定を差し替えた場合は、以前の再生時間を引き継がないように `CarEffect` が発進用の `Playback` を停止します。

### 外部ファイルや編集画面への拡張

現時点の既定値は C++ で定義しています。JSON 読み込みや ImGui 編集を追加する場合は、編集用の `ParticleEffect` を作り、確定時に新しい設定として渡せます。粒子の経過時間や車輪ごとの履歴は保存対象から外せます。

テクスチャやシェーダーのパスも変更する場合は、変更後の設定一式を `CarEffectAssets::Preload(sceneName, effects)` に渡し、読み込みに成功してから `car.ApplyParticleEffects(effects)` を呼びます。適用に失敗した場合は以前の発生設定が維持されます。

## 7. タイヤ跡と共有する情報

砂煙とタイヤ跡は、同じサスペンションの接地情報を使います。砂煙は空間を移動する粒子として、タイヤ跡は地面の決まった位置に残る深さと時刻として管理します。

```mermaid
flowchart LR
    Writer[TireTrackWriter] -->|接地点を取得| Suspension[Suspension]
    Writer -->|接地が続いた区間を記録| Tracks[TireTrackSystem]
    Desert[DesertRenderer] -->|変更範囲を取得して転送| Tracks
```

- 車両の [TireTrackWriter](../Engine/Game/Component/TireTrackWriter.cpp) は前回と今回の接地点、タイヤ幅、進行方向を `TireTrackSystem::Stamp()` に渡し、更新されたトレッド模様の位相を車輪ごとに保持します。離地や再配置をまたいで線を引かないように、接地点の履歴を切ります。
- [Ground](../engine/game/object/Ground.cpp) の [TireTrackSystem](../Engine/Game/Component/TireTrackSystem.cpp) は区画ごとに跡を記録し、固定更新で時刻を進めます。全輪の書き込み後に `LateUpdate()` で最後の接地から 20 秒経った区画を取り除きます。
- [DesertRenderer](../Engine/Game/Component/DesertRenderer.cpp) は区画とテクスチャ配列の層を対応付け、変更範囲を転送します。転送が完了してから `ClearChanges()` で変更範囲をリセットします。

地面に残る溝や風で流れる砂、車輪から舞い上がる砂の見え方は [砂漠の描画技術](desert-atmosphere.md) に、発進・着地音の制作と再生条件は [効果音の資料](sound-effects.md) にまとめています。
