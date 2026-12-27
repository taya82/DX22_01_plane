# 砂漠走行ゲームのSE素材リスト

フリーランとタイムアタック（Stage 01〜03）で走行音を共用する。素材の保存先は `Assets/SE/`。各行を1素材として数え、同じ音を使う場面をまとめた。

**[走行デモと各SEを試聴する](se-preview.html)**　「走行デモ 4音」は01〜03と05の走行音を既存の発進音・風切り・レースの合図・ステージBGMに重ねて再生する。ゲーム内では01〜14、16〜18、20〜22の計20音を使用する。15の底付き音は休止中。19のロゴ着地音は単体試聴のみ。既存の `getSE.wav` はアタックが短く、ステージBGMのギターに埋もれやすかったため、通過音には専用の `Checkpoint.wav` を選んだ。`getSE.wav` とその登録はそのまま残している。

## 優先度A　最初に揃える12種

| No. | SE | ファイル | 再生 | 鳴らす場面・音の方向性 |
|---|---|---|---|---|
| 01 | エンジン低回転 | `EngineIdle.wav` | ループ | スタート待機中、停車中、低速時。アクセルを離すと徐々に戻る低い音。 |
| 02 | エンジン高回転 | `EngineDrive.wav` | ループ | 加速・高速走行。車速と駆動状態に合わせて01と音量を入れ替える。タイトルで車が発進する場面にも使う。 |
| 03 | 砂地の走行 | `SandRoll.wav` | ループ | 接地走行中に砂粒を踏むザラザラした音。速度に合わせて強くし、停車中と全輪が浮いた間は消す。 |
| 04 | 空転（タイトル専用） | `SandSlip.wav` | ループ | タイトルで発進前にタイヤが接地して空転している間だけ鳴らす。離地時と発進時に止める。 |
| 05 | 着地 | `Landing.wav` | 単発 | ジャンプ後の最初の接地で、車重を感じる低い衝撃と砂の音。タイトルの車が落ちてくる演出にも使う。 |
| 06 | カウントダウン | `Countdown.wav` | 単発 | ロード画面が消え、「3」「2」「1」が表示されるたびに同じ短い電子音を1回。両モード共通。 |
| 07 | スタート | `Go.wav` | 単発 | 「GO」と操作解禁に同期。06より高く長い音で、同時に始まるBGMの中でも聞き取れるようにする。 |
| 08 | チェックポイント通過 | `Checkpoint.wav` | 単発 | 順番どおりの通過が成立し、ゲートが青く光る瞬間。アーチの間隔に合わせた金属音と風の音。 |
| 09 | ゴール | `Finish.wav` | 単発 | タイムが確定し「FINISH」が出る瞬間。08と区別できる華やかな音。余韻を含めて2.5秒以内に収める。 |
| 10 | 選択移動 | `UiMove.wav` | 単発 | ステージ、ポーズ項目、プリセット、タブ、確認画面の選択が変わった瞬間。小さく短いクリック音。 |
| 11 | 決定 | `UiConfirm.wav` | 単発 | タイトル開始、ステージ決定、リトライ、リザルトから次の選択画面へ進む操作、確認の承認。明るい音。 |
| 12 | キャンセル・戻る | `UiBack.wav` | 単発 | 選択の取り消し、ポーズ解除、確認画面を閉じる操作。決定と聞き分けられる下降音。 |

## 走行5音の試聴と出典

「走行デモ 4音」は15.6秒。タイトル専用の空転音は「砂の蹴り出し」の場面を「タイトル発進」にすると発進直前の0.8秒間に聞ける。低回転と高回転の音量と再生速度を変えて、加速と減速を表現した。11秒付近のジャンプでタイヤの音だけが消える。12.18秒で着地音を1回鳴らし、接地走行の音を戻す。デモはゲームと同じ最大音量で、場面の切り替えと車速の変化を試聴用に設定している。各素材は44.1 kHz、16 bit、モノラルのPCM WAV。

| ファイル | 秒数 | 最大音量 | 選定と加工 |
|---|---:|---:|---|
| [EngineIdle.wav](../Assets/SE/EngineIdle.wav) | 5.162 | 0.40 | 回転の脈が聞こえるアイドリングに、V8の低い排気音を重ねた。 |
| [EngineDrive.wav](../Assets/SE/EngineDrive.wav) | 3.452 | 0.44 | 高回転の一定音に低回転と共通の録音を混ぜた。加速で音が切り替わっても同じ車に聞こえるようにした。 |
| [SandRoll.wav](../Assets/SE/SandRoll.wav) | 7.200 | 0.19 | タイヤが砂利を踏む音を帯域ごとに重ね、長く流してもエンジンを覆わないように調整した。 |
| [SandSlip.wav](../Assets/SE/SandSlip.wav) | 4.200 | 0.32 | 砂利の上でタイヤが滑る音を中心に、走行音よりも乾いた高い摩擦音を残した。 |
| [Landing.wav](../Assets/SE/Landing.wav) | 0.740 | 0.66 | 低い打音を約0.1秒ずらして重ね、車体が沈み込んだ後に砂粒が散るようにした。 |

元素材はいずれもCC0。ループ4音は切り出した区間の前後を重ね、繰り返したときの音の切れ目を抑えた。

- **エンジン**　mhadの [engine_idle](https://freesound.org/people/mhad/sounds/390788/) と [engine_model_high_revs_3](https://freesound.org/people/mhad/sounds/390790/)、overmediumの [v8 engine rev](https://freesound.org/people/overmedium/sounds/651534/)、Beetlemuseの [Car Go Fast!](https://freesound.org/people/Beetlemuse/sounds/678961/) を使用。
- **走行・滑り**　発進音のE案と同じBigSoundBankの [Bike on gravel #1](https://bigsoundbank.com/bike-on-gravel-mtb-1-s1284.html) と [#2](https://bigsoundbank.com/bike-on-gravel-mtb-2-s1285.html) を使用。滑りにはprsvlの [Braking on gravel](https://freesound.org/people/prsvl/sounds/437537/) とiwanPlaysの [Grab Gravel 1](https://freesound.org/people/iwanPlays/sounds/567253/) を加えた。
- **着地**　Kenneyの [Impact Sounds](https://kenney.nl/assets/impact-sounds) の `impactSoft_heavy_001`、`impactSoft_heavy_002`、`impactPunch_heavy_001`、`impactWood_heavy_001` に、上記のBike on gravel #2、Braking on gravel、Grab Gravel 1を重ねた。

## 選定したレース・UI素材の出典

全7音は44.1 kHz、16 bit、モノラルのPCM WAV。下表の各素材は [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) で公開されたものを使用した。表の素材名は拡張子 `.ogg` を省略。音量・音程調整、無音の除去、フェード、重ね合わせを施した。

| ファイル | 秒数 | 元素材 | 調整内容 |
|---|---:|---|---|
| [Countdown.wav](../Assets/SE/Countdown.wav) | 0.520 | K / countdown、U / switch26 | 1回分を切り出し、低域の偏りを除去。毎秒の合図の後に間を残す。 |
| [Go.wav](../Assets/SE/Go.wav) | 0.800 | K / countdown、U / switch7、P / impactSoft_heavy_000 | 終わりの高い合図を切り出し、GOの表示時間に合わせた。 |
| [Checkpoint.wav](../Assets/SE/Checkpoint.wav) | 0.480 | P / impactBell_heavy_002・impactBell_heavy_000・impactMetal_medium_000、I / open_001 | 0.09秒間隔の金属音と、open_001を細かく分割・再配置した風の音を合わせた。 |
| [Finish.wav](../Assets/SE/Finish.wav) | 1.720 | P / impactPunch_heavy_001・impactPlate_light_001・impactBell_heavy_000、I / confirmation_004・open_001 | 低い打音に上昇音と風の音を重ね、リザルトBGM開始前に余韻を収めた。 |
| [UiMove.wav](../Assets/SE/UiMove.wav) | 0.096 | U / switch26・click4 | 素早い連続操作でも輪郭が残る短いクリック音。 |
| [UiConfirm.wav](../Assets/SE/UiConfirm.wav) | 0.216 | U / switch7、I / confirmation_001 | スイッチ音に短い上昇音を合わせた。 |
| [UiBack.wav](../Assets/SE/UiBack.wav) | 0.224 | U / switch20、I / confirmation_001 | 決定と同じ上昇音の一部を逆再生し、低めのスイッチ音を重ねた。 |

- K　kheetor [Race Start Countdown](https://opengameart.org/content/race-start-countdown) のCC0ライセンスを選択。
- U　Kenney [UI Audio](https://kenney.nl/assets/ui-audio) ／ [収録音の試聴・入手元](https://cc0-sounds.exi.software/collection/kenney_uiaudio/)
- I　Kenney [Interface Sounds](https://kenney.nl/assets/interface-sounds) ／ [収録音の試聴・入手元](https://cc0-sounds.exi.software/collection/kenney_interfacesounds/)
- P　Kenney [Impact Sounds](https://kenney.nl/assets/impact-sounds) ／ [収録音の試聴・入手元](https://cc0-sounds.exi.software/collection/kenney_impactsounds/)

## ゲーム内の初期音量

[AudioManager.cpp](../Engine/System/Audio/AudioManager.cpp) の `OnAwake()` で `LoadSound()` の第4引数に音量を指定する。共通の走行ループは無音で登録し、[Car.cpp](../Engine/Game/Object/Car.cpp) で再生開始時と走行中の音量を設定する。BGMは曲全体の平均的な音量が揃うように調整した。ポーズ中はステージBGMと砂漠の環境風を通常の半分にし、再開時に元に戻す。

| グループ | 音量（0〜1） |
|---|---|
| BGM | タイトル 0.48、リザルト 0.50、ステージ 0.60、フリーラン 0.64 |
| レース | カウントダウン 0.48、スタート 0.64、チェックポイント 0.68、ゴール 0.58 |
| エンジン | 低回転 0〜0.40、高回転 0〜0.44 |
| 走行 | 砂地の走行 0〜0.19、タイトル専用の空転 0.32、着地 0.66、風切り 0〜0.28、砂の蹴り出し 0.46 |
| UI | 選択移動 0.62、決定 0.68、キャンセル 0.62、パネル表示 0.55、プリセット成功 0.60、失敗 0.64 |
| 演出 | ロゴ 0.72、砂漠の環境風 0.21、調整ダイヤル 0.44、リザルト表示 0.71 |

試聴ページの `gains` にも同じ値を設定している。風切りはゲームでは無音から開始し、試聴ページでは最大音量に加減速の係数を掛ける。試聴ページの音量スライダーはBGMとSEの両方にかかる。

## 優先度B　走行や調整の手応えを強める6種

[試聴ページ](se-preview.html)の「走行・調整 5音」で、急発進から加速、プリセット操作までをフリーランのBGMと一緒に12秒で確認できる。各ファイルは44.1 kHz、16 bit、モノラルのPCM WAV。風切りのみループ、ほかは単発。

| No. | SE | ファイル | 長さ | 音量 | 再生タイミングと選定理由 |
|---|---|---|---:|---:|---|
| 13 | 風切り | [WindSpeed.wav](../Assets/SE/WindSpeed.wav) | 10秒 | 0〜0.28 | カウントダウン時に無音でループを開始。60 km/hを超えると徐々に強め、240 km/hで最大にする。ジャンプ中も車速に追従し、ポーズ中は消音する。 |
| 14 | 砂の蹴り出し | [SandLaunch.wav](../Assets/SE/SandLaunch.wav) | 1.380秒 | 0.46 | E案を採用。急発進で砂煙が噴き上がる瞬間に鳴らし、再生間隔を1.38秒以上空ける。タイトルでは空転が終わった瞬間だけ鳴らす。 |
| 15 | サスペンションの底付き | [SuspensionHit.wav](../Assets/SE/SuspensionHit.wav) | 0.215秒 | — | ゲーム内・通し試聴ともに休止中。素材のみ保管。 |
| 16 | パネル表示 | [UiOpen.wav](../Assets/SE/UiOpen.wav) | 0.200秒 | 0.55 | ポーズ、調整パネル、上書き・破棄・終了の確認画面を開くとき。引き出しが止まる直前にスイッチ音を添えた。 |
| 17 | プリセット操作成功 | [PresetSuccess.wav](../Assets/SE/PresetSuccess.wav) | 0.336秒 | 0.60 | 保存・読込の成功時。通常の決定音と区別できるよう、短い上昇音を2つに分けた。 |
| 18 | プリセット操作失敗 | [UiError.wav](../Assets/SE/UiError.wav) | 0.234秒 | 0.64 | 保存失敗時や読込後の使用中スロットの記録失敗時に短く鳴らす。空スロットの読込ボタンは従来どおり無効。 |

### 砂の蹴り出しの候補

[発進音の比較](se-preview.html#compare)で「順番に比較」を押すと、ゲームで採用したE案、変更前の音、D案、F案を同じ音量設定（0.46）で再生する。「E・A〜C」に切り替えると旧候補も確認できる。場面はレース開始、フリーラン、タイトル発進、効果音のみから選択できる。発進までの時間は比較用に固定。

[SandDustRenderer.cpp](../Engine/Game/Component/SandDustRenderer.cpp) では発進時に1輪あたり24個の粒子を一気に弾き、その後の1.5秒間に32個を追加する。D〜Fは最初の噴き上がりに低い摩擦音を重ね、砂が広がる間は粒の音を残した。

| 候補 | 長さ | 聴きどころ |
|---|---:|---|
| [D　重い蹴り出し](SE/SandLaunchD.wav) | 1.12秒 | 最初にタイヤが砂を押し込む低音を強調し、粒の音は早めに引かせた。 |
| [E　砂煙の噴き上がり（採用）](SE/SandLaunchE.wav) | 1.38秒 | 発進と同時に太い摩擦音が立ち上がり、細かい砂の音が後ろに広がる。 |
| [F　砂利の巻き上げ](SE/SandLaunchF.wav) | 1.60秒 | タイヤの回転に合わせて粗い砂利が巻き上がる響きを長く残した。 |
| [A　タイヤの食いつき](SE/SandLaunchA.wav) | 0.59秒 | 砂利道を転がるタイヤの低めの摩擦音を中心に、砂を押し出す重みを出した。 |
| [B　細かい砂](SE/SandLaunchB.wav) | 0.47秒 | タイヤの滑る音を短く整え、耳につく中域を抑えた。GOと同時に鳴っても合図が聞き取りやすい。 |
| [C　砂利の飛び散り](SE/SandLaunchC.wav) | 0.78秒 | 摩擦音が立ち上がった後に小石が散る音を重ね、空転後の砂煙に合わせて余韻を長くした。 |

6案ともCC0の実録素材を加工。BigSoundBankの [Bike on gravel #1](https://bigsoundbank.com/bike-on-gravel-mtb-1-s1284.html) と [#2](https://bigsoundbank.com/bike-on-gravel-mtb-2-s1285.html)、prsvlの [Braking on Gravel Bike](https://freesound.org/people/prsvl/sounds/437537/) を使用。C〜FにはiwanPlaysの [Grab Gravel 1](https://freesound.org/people/iwanPlays/sounds/567253/) を加えた。

### 走行・調整6音の素材と加工

いずれもCC0公開素材を使用。UとPは上記のKenneyの効果音集を指す。移動音はSpritePilotの [Movement](https://spritepilot.com/free-game-assets/sound-effects/movement)、操作音は同じく [Interface](https://spritepilot.com/free-game-assets/sound-effects/interface) から選んだ。

- **風切り**　Mildly Useless [Wind Loop](https://mildlyuseless.com/res/ambience-wind-loop) を10秒周期に短縮。帯域ごとに開始位置や再生方向を変えて重ね、速度に伴う音量の変化は試聴ページ側で付けた。
- **砂の蹴り出し**　上記のE案を使用。[変更前の音](SE/SandLaunchOriginal.wav) はMovementの `steps-sand` と逆再生した `slide` に、Pの `footstep_snow_000`、`impactSoft_heavy_002` を重ねたもの。
- **底付き**　Pの `impactPlate_heavy_001`、`impactPunch_heavy_001`、`impactMetal_heavy_000` に、少し遅らせたUの `switch30` を重ねた。
- **パネル表示**　Interfaceの `menu-open` にMovementの `slide` を薄く重ね、Uの `switch27` と `switch20` で動きの始点と終点を示した。
- **成功**　Interfaceの `confirm` を2音に切り分け、音程を下げて間隔を短縮。Uの `switch7` と `switch27` で既存の決定音やダイヤル音と音色を揃えた。
- **失敗**　Interfaceの `error` の前半にUの `switch20` と `switch30` を重ね、高域を抑えた。

## 優先度C　演出を加える4種

試聴ページの「演出 3音」では、タイトル、フリーランの調整画面、ゴールからリザルトへの切り替えを約14秒にまとめた。各ファイルは44.1 kHz、16 bit、モノラルのPCM WAV。以下の音量はゲーム本体と試聴ページで共通。

| No. | SE | ファイル | 長さ | 音量 | 再生タイミングと選定理由 |
|---|---|---|---:|---:|---|
| 19 | タイトルロゴ | [LogoDrop.wav](../Assets/SE/LogoDrop.wav) | 0.580秒 | 0.72 | ゲーム内での再生は休止中。低い打音に金属の響きと短い砂の音を重ね、同時に始まるギターが聞こえるように余韻を短くした。 |
| 20 | 砂漠の環境風 | [DesertWind.wav](../Assets/SE/DesertWind.wav) | 24秒 | 0.21 | タイトル・ステージ選択はイントロ開始時、フリーラン・タイムアタックはカウントダウン開始時からループ。走行中も流し、ゴールとシーン遷移でフェードアウトする。 |
| 21 | 調整ダイヤル | [UiTick.wav](../Assets/SE/UiTick.wav) | 0.046秒 | 0.44 | サスペンションの設定値が変化したときの小さな機械音。選択移動音の半分ほどの長さにして、連続操作時は0.13秒以上の間隔を空ける。 |
| 22 | リザルト表示 | [ResultTime.wav](../Assets/SE/ResultTime.wav) | 0.490秒 | 0.71 | ゴールの2.5秒後、全音声停止後にリザルトBGMと同時に鳴らす。時計の刻みと短い2音でタイム確定を伝える。 |

### 演出4音の素材と加工

いずれもCC0公開素材を使用。UとPは上記のKenneyの効果音集を指す。

- **ロゴ**　Pの `impactPlate_light_002`、`impactPunch_heavy_000`、`impactBell_heavy_001` とUの `switch30` を音程調整して重ねた。砂の余韻は下記の環境風から抽出した。
- **環境風**　SpritePilot [Desert wind](https://spritepilot.com/free-game-assets/sound-effects/ambient) と Mildly Useless [Wind Loop](https://mildlyuseless.com/res/ambience-wind-loop) を帯域別に調整。各素材の再生速度と開始位置をずらし、24秒で元の位置に戻るようにした。
- **ダイヤル**　Uの `switch27` と Mildly Useless [Typing Tick](https://mildlyuseless.com/res/ui-typing-tick) のアタックを使い、後半を短くフェードアウトした。
- **リザルト**　Mildly Useless [Clock Tick](https://mildlyuseless.com/res/foley-clock-tick) と [Copy Confirm](https://mildlyuseless.com/res/ui-copy-confirm) にPの `impactBell_heavy_002` と `impactMetal_medium_002` を合わせた。リザルトBGM冒頭の音程に合わせて短い響きを調整した。

## 再生タイミングの確認先

- **走行**　[Car.cpp](../Engine/Game/Object/Car.cpp) で車速と接地状態に合わせて砂の走行音を調整する。空転音は [TitleCar.cpp](../Engine/Game/Object/TitleCar.cpp) が発進前の演出中だけ再生し、フリーランとタイムアタックでは使用しない。
- **着地・急発進**　[SandDustRenderer.cpp](../Engine/Game/Component/SandDustRenderer.cpp) は全輪が0.15秒以上浮いた後の初回接地で砂を弾く。着地音も同じ更新で車体1台につき1回鳴らす。タイトルでは車が落下したときだけ着地音を鳴らし、空転終了時に発進音を鳴らす。フリーランの車体リセット時には接地履歴をクリアする。
- **スタート**　[TimeAttackDisplay.cpp](../Engine/Game/Object/TimeAttackDisplay.cpp) の表示に同期し、各数字への切り替わりで1回だけ鳴らす。最初の「3」はロード解除時。フリーランとタイムアタックで共用する。
- **ゲート・ゴール**　[StageManager.cpp](../Engine/Game/Object/StageManager.cpp) の `MarkPassed()` と `Finished` への遷移を使い分ける。ゴールでは通過音を重ねない。[TimeAttackScene.cpp](../Engine/Game/Scene/TimeAttackScene.cpp) はゴールの2.5秒後に全音声を停止してリザルトBGMを開始する。タイム確定音は全停止後、リザルトの初回表示時にだけ鳴らす。
- **UI**　[StageSelectMenu.cpp](../Engine/Game/Object/StageSelectMenu.cpp)、[PausePanel.cpp](../Engine/Game/Object/PausePanel.cpp)、[FreeRunReturnPanel.cpp](../Engine/Game/Object/FreeRunReturnPanel.cpp)、[SuspensionTuningPanel.cpp](../Engine/Game/Object/SuspensionTuningPanel.cpp) で、入力を受け付けて状態が変わったときだけ鳴らす。保存・読込の成否を鳴らす場合は同時の決定音を省く。
- **ループ音**　[AudioManager.cpp](../Engine/System/Audio/AudioManager.cpp) の `Play()` は同じキーを先頭から再生し直す。共通の走行音はタイトルのイントロ開始時または走行前のカウントダウン開始時に1回呼び、走行中は `SetVolume()`、エンジンの音程は `SetFrequencyRatio()` で調整する。ポーズ中は走行ループを消音し、再開後の固定更新で戻す。ゴールやシーン遷移では走行音の更新を止めてフェードアウトする。
