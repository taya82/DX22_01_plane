//=============================================================================
// DirectWrite
//-----------------------------------------------------------------------------
// Direct2D / DirectWrite をまとめて扱うメインクラス。.cpp
//-----------------------------------------------------------------------------
// 【初心者向けコメント付き版】
//
// このファイルは、DirectWrite / Direct2D を使って、
// ゲーム画面に文字を描画するためのクラス実装です。
//
// 大きな役割は次の4つです。
//   1. Direct2D / DirectWrite の初期化
//   2. Assets フォルダなどに置いた独自フォントの読み込み
//   3. 文字列の描画、影付き描画
//   4. RPG風の1文字ずつ表示や、一部だけ色を変える描画
//
// DirectWrite は COM という仕組みで動くため、
// Microsoft::WRL::ComPtr を使って自動解放できるようにしています。
//=============================================================================

#include "DirectWrite.h"

#include <cassert>  // assert: デバッグ中に「想定外」を見つけるため
#include <cstdio>   // fwprintf: エラーメッセージ出力用
#include <limits>   // numeric_limits: int の最大値チェック用
#include <new>      // std::nothrow: new が失敗したとき例外ではなく nullptr を返す

// Direct2D 用ライブラリ。文字を画面へ描くときに使う。
#pragma comment(lib, "d2d1.lib")
// DirectWrite 用ライブラリ。文字の書式・レイアウト作成に使う。
#pragma comment(lib, "dwrite.lib")

// ComPtr は COM オブジェクトを安全に扱うスマートポインタ。
// Release() の呼び忘れを防いでくれる。
using Microsoft::WRL::ComPtr;

// 無名名前空間。この中の関数は、この cpp ファイル内だけで使える。
namespace
{
    // ComPtr を空にする補助関数。
    template<class T>
    void SafeReset(ComPtr<T>& ptr)
    {
        ptr.Reset();
    }

    // ポインタが nullptr なら E_POINTER、正常なら S_OK を返す補助関数。
    HRESULT HrIfNull(const void* p)
    {
        return p ? S_OK : E_POINTER;
    }

    // std::string で受け取った文字列を、DirectWrite が扱いやすい std::wstring に変換する。
    std::wstring MultiByteToWide(UINT codePage, DWORD flags, std::string_view text)
    {
        if (text.empty())
        {
            return {};
        }

        if (text.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
        {
            return {};
        }

        const int srcLen = static_cast<int>(text.size());
        const int len    = MultiByteToWideChar(codePage, flags, text.data(), srcLen, nullptr, 0);

        if (len <= 0)
        {
            return {};
        }

        std::wstring result(static_cast<size_t>(len), L'\0');
        const int converted = MultiByteToWideChar(codePage, flags, text.data(), srcLen, result.data(), len);

        if (converted <= 0)
        {
            return {};
        }
        return result;
    }

    // 指定されたパスにファイルが存在するか確認する。
    bool FileExists(const std::wstring& path)
    {
        const DWORD attr = GetFileAttributesW(path.c_str());
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }
}  // namespace

//=============================================================================
// CustomFontFileEnumerator
//-----------------------------------------------------------------------------
// DirectWrite に「このフォントファイルを順番に読んでください」と伝えるクラス。
// Enumerator は「順番に取り出す係」という意味。
//=============================================================================
//-----------------------------------------------------------------------------
// CustomFontFileEnumerator コンストラクタ
//-----------------------------------------------------------------------------
// DirectWrite が読み込むフォントファイルの一覧を受け取って保存する。
// factory は DirectWrite のオブジェクトを作成するための「工場」。
CustomFontFileEnumerator::CustomFontFileEnumerator(IDWriteFactory* factory, std::vector<std::wstring> fontFilePaths) :
    m_factory(factory),
    m_fontFilePaths(std::move(fontFilePaths))
{}

// COM のお約束関数。
// 「このオブジェクトは指定されたインタフェースとして使えますか？」という問い合わせに答える。
HRESULT CustomFontFileEnumerator::QueryInterface(REFIID iid, void** ppvObject)
{
    if (!ppvObject)
    {
        return E_POINTER;
    }

    if (iid == __uuidof(IUnknown) || iid == __uuidof(IDWriteFontFileEnumerator))
    {
        *ppvObject = static_cast<IDWriteFontFileEnumerator*>(this);
        AddRef();
        return S_OK;
    }

    *ppvObject = nullptr;
    return E_NOINTERFACE;
}

// COM の参照カウントを1増やす。
// 参照カウントは「このオブジェクトを使っている人が何人いるか」を表す。
ULONG CustomFontFileEnumerator::AddRef()
{
    return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
}

// COM の参照カウントを1減らす。
// 0になったら、もう誰も使っていないので delete する。
ULONG CustomFontFileEnumerator::Release()
{
    const ULONG count = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
    if (count == 0)
    {
        delete this;
    }
    return count;
}

// 次のフォントファイルへ進む。
// hasCurrentFile が TRUE なら、まだ読み込むフォントファイルがある。
HRESULT CustomFontFileEnumerator::MoveNext(BOOL* hasCurrentFile) noexcept
{
    if (!hasCurrentFile)
    {
        return E_POINTER;
    }

    ++m_currentFileIndex;
    *hasCurrentFile =
        (m_currentFileIndex >= 0 && m_currentFileIndex < static_cast<int>(m_fontFilePaths.size())) ? TRUE : FALSE;

    return S_OK;
}

// 現在指しているフォントファイルを、DirectWrite 用の IDWriteFontFile として作成する。
HRESULT CustomFontFileEnumerator::GetCurrentFontFile(IDWriteFontFile** fontFile) noexcept
{
    if (!fontFile)
    {
        return E_POINTER;
    }
    *fontFile = nullptr;

    if (!m_factory)
    {
        return E_FAIL;
    }
    if (m_currentFileIndex < 0 || m_currentFileIndex >= static_cast<int>(m_fontFilePaths.size()))
    {
        return E_FAIL;
    }

    return m_factory->CreateFontFileReference(m_fontFilePaths[static_cast<size_t>(m_currentFileIndex)].c_str(),
                                              nullptr,
                                              fontFile);
}

//=============================================================================
// CustomFontCollectionLoader
//-----------------------------------------------------------------------------
// Assets/font などにある独自フォントファイルを DirectWrite に認識させるローダー。
//=============================================================================
// CustomFontCollectionLoader も COM オブジェクトなので QueryInterface が必要。
HRESULT CustomFontCollectionLoader::QueryInterface(REFIID iid, void** ppvObject)
{
    if (!ppvObject)
    {
        return E_POINTER;
    }

    if (iid == __uuidof(IUnknown) || iid == __uuidof(IDWriteFontCollectionLoader))
    {
        *ppvObject = static_cast<IDWriteFontCollectionLoader*>(this);
        AddRef();
        return S_OK;
    }

    *ppvObject = nullptr;
    return E_NOINTERFACE;
}

// CustomFontCollectionLoader の参照カウントを増やす。
ULONG CustomFontCollectionLoader::AddRef()
{
    return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
}

// CustomFontCollectionLoader の参照カウントを減らす。
// 0になったら自分自身を破棄する。
ULONG CustomFontCollectionLoader::Release()
{
    const ULONG count = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
    if (count == 0)
    {
        delete this;
    }
    return count;
}

// DirectWrite から「フォント一覧を作って」と呼ばれる関数。
// ここで CustomFontFileEnumerator を作って返すことで、
// Assets/font などの独自フォントを DirectWrite に認識させる。
HRESULT CustomFontCollectionLoader::CreateEnumeratorFromKey(IDWriteFactory* factory,
                                                            void const* /*collectionKey*/,
                                                            UINT32 /*collectionKeySize*/,
                                                            IDWriteFontFileEnumerator** fontFileEnumerator) noexcept
{
    if (!factory || !fontFileEnumerator)
    {
        return E_POINTER;
    }
    *fontFileEnumerator = nullptr;

    auto* enumerator = new (std::nothrow) CustomFontFileEnumerator(factory, m_fontFilePaths);

    if (!enumerator)
    {
        return E_OUTOFMEMORY;
    }

    *fontFileEnumerator = enumerator;
    return S_OK;
}

//=============================================================================
// DirectWrite
//=============================================================================
// デストラクタ。
// DirectWrite オブジェクトが破棄されるとき、Direct2D / DirectWrite のリソースを解放する。
DirectWrite::~DirectWrite()
{
    Shutdown();
}

//-----------------------------------------------------------------------------
// Shutdown
//-----------------------------------------------------------------------------
// Init で作成した Direct2D / DirectWrite 関連のリソースを解放する。
// ゲーム終了時や、再初期化前に呼ばれる。
void DirectWrite::Shutdown()
{
    if (m_loaderRegistered && m_dwriteFactory && m_fontCollectionLoader)
    {
        m_dwriteFactory->UnregisterFontCollectionLoader(m_fontCollectionLoader.Get());
    }

    m_loaderRegistered = false;

    m_fontFiles.clear();
    m_fontNames.clear();
    m_currentText.clear();
    m_totalTime = 0.0f;

    fontCollection.Reset();
    m_textLayout.Reset();
    m_textFormat.Reset();
    m_textBrush.Reset();
    m_shadowBrush.Reset();
    m_fontCollectionLoader.Reset();
    m_dwriteFactory.Reset();
    m_renderTarget.Reset();
    m_backBuffer.Reset();
    m_d2dFactory.Reset();
}

//-----------------------------------------------------------------------------
// Init
//-----------------------------------------------------------------------------
// DirectWrite クラスの初期化処理。
// swapChain からバックバッファを取得し、Direct2D の描画先を作り、
// DirectWrite の Factory とカスタムフォントローダーを準備する。
HRESULT DirectWrite::Init(IDXGISwapChain* swapChain)
{
    if (!swapChain)
    {
        return E_POINTER;
    }

    // すでに初期化済みだった場合に備えて、一度きれいに解放する。
    Shutdown();

    // SwapChain の0番目のバッファ、つまり画面に表示するバックバッファを取得する。
    HRESULT hr = swapChain->GetBuffer(0, IID_PPV_ARGS(m_backBuffer.GetAddressOf()));
    if (FAILED(hr))
    {
        return hr;
    }

    // Direct2D の Factory を作成する。
    // Factory は Direct2D オブジェクトを作るための「工場」のようなもの。
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, m_d2dFactory.GetAddressOf());
    if (FAILED(hr))
    {
        return hr;
    }

    // Direct2D の描画先設定。
    // DXGI のバックバッファへ Direct2D で文字を描けるようにする。
    const D2D1_RENDER_TARGET_PROPERTIES props =
        D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                                     D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_PREMULTIPLIED));

    // バックバッファを Direct2D の RenderTarget として扱えるようにする。
    // これにより、DirectX の画面上へ Direct2D/DirectWrite の文字を描ける。
    hr = m_d2dFactory->CreateDxgiSurfaceRenderTarget(m_backBuffer.Get(), &props, m_renderTarget.GetAddressOf());
    if (FAILED(hr))
    {
        return hr;
    }

    // ClearType を有効にして、文字のギザギザを減らして見やすくする。
    m_renderTarget->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);

    // DirectWrite の Factory を作成する。
    // 文字の書式や TextLayout はこの Factory から作る。
    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                             __uuidof(IDWriteFactory),
                             reinterpret_cast<IUnknown**>(m_dwriteFactory.GetAddressOf()));
    if (FAILED(hr))
    {
        return hr;
    }

    // 独自フォントを読み込むためのローダーを作成する。
    // new(std::nothrow) はメモリ確保に失敗した場合 nullptr を返す。
    m_fontCollectionLoader.Attach(new (std::nothrow) CustomFontCollectionLoader());
    if (!m_fontCollectionLoader)
    {
        return E_OUTOFMEMORY;
    }

    // DirectWrite に「このローダーを使って独自フォントを探してよい」と登録する。
    hr = m_dwriteFactory->RegisterFontCollectionLoader(m_fontCollectionLoader.Get());
    if (FAILED(hr))
    {
        return hr;
    }
    m_loaderRegistered = true;

    hr = FontLoader();
    if (FAILED(hr))
    {
        return hr;
    }

    // 最後に現在設定 m_setting から TextFormat と Brush を作る。
    return CreateTextFormat();
}

// 現在使うフォント設定をまとめて変更する。
// FontData には、フォント種類・サイズ・色・影色などが入っている。
void DirectWrite::SetFont(FontData setting)
{
    m_setting = std::move(setting);

    const HRESULT hr = CreateTextFormat();
    assert(SUCCEEDED(hr) && "DirectWrite::SetFont failed.");
}

// FontData を直接作らなくても、引数でフォント設定をまとめて変更できる便利関数。
void DirectWrite::SetFonts(FontList::FontName fontName,
                           DWRITE_FONT_WEIGHT fontWeight,
                           DWRITE_FONT_STYLE fontStyle,
                           DWRITE_FONT_STRETCH fontStretch,
                           FLOAT fontSize,
                           std::wstring localeName,
                           DWRITE_TEXT_ALIGNMENT textAlignment,
                           D2D1_COLOR_F color,
                           D2D1_COLOR_F shadowColor,
                           D2D1_POINT_2F shadowOffset)
{
    FontData setting;
    setting.font          = fontName;
    setting.fontWeight    = fontWeight;
    setting.fontStyle     = fontStyle;
    setting.fontStretch   = fontStretch;
    setting.fontSize      = fontSize;
    setting.localeName    = std::move(localeName);
    setting.textAlignment = textAlignment;
    setting.Color         = color;
    setting.shadowColor   = shadowColor;
    setting.shadowOffset  = shadowOffset;

    SetFont(setting);
}

//-----------------------------------------------------------------------------
// CreateTextFormat
//-----------------------------------------------------------------------------
// DirectWrite の「文字の基本書式」を作る。
// 書式には、フォント名、太さ、サイズ、ロケール、配置などが含まれる。
HRESULT DirectWrite::CreateTextFormat()
{
    if (!m_dwriteFactory || !m_renderTarget)
    {
        return E_FAIL;
    }

    m_textFormat.Reset();
    m_textLayout.Reset();
    m_currentText.clear();

    // enum で指定されたフォント番号から、実際のフォントファミリー名を取得する。
    std::wstring familyName           = ResolveFontFamilyName(m_setting.font);
    IDWriteFontCollection* collection = fontCollection.Get();

    // 万が一フォント名が取れない場合は、Windows標準フォントへ逃がす。
    if (familyName.empty())
    {
        familyName = L"Yu Gothic UI";
        collection = nullptr;
    }

    // DirectWrite に「このフォント、このサイズ、この太さで文字を描きたい」と伝える。
    HRESULT hr = m_dwriteFactory->CreateTextFormat(familyName.c_str(),
                                                   collection,
                                                   m_setting.fontWeight,
                                                   m_setting.fontStyle,
                                                   m_setting.fontStretch,
                                                   m_setting.fontSize,
                                                   m_setting.localeName.c_str(),
                                                   m_textFormat.GetAddressOf());
    if (FAILED(hr))
    {
        // Fallback to a system font.
        hr = m_dwriteFactory->CreateTextFormat(L"Yu Gothic UI",
                                               nullptr,
                                               m_setting.fontWeight,
                                               m_setting.fontStyle,
                                               m_setting.fontStretch,
                                               m_setting.fontSize,
                                               m_setting.localeName.c_str(),
                                               m_textFormat.GetAddressOf());
        if (FAILED(hr))
        {
            return hr;
        }
    }

    // 左寄せ・中央寄せ・右寄せなどの横方向配置を設定する。
    hr = m_textFormat->SetTextAlignment(m_setting.textAlignment);
    if (FAILED(hr))
    {
        return hr;
    }

    return CreateBrushes();
}

// 文字色用ブラシと影色用ブラシを作成する。
// Direct2D では、色を塗る道具を Brush と呼ぶ。
HRESULT DirectWrite::CreateBrushes()
{
    if (!m_renderTarget)
    {
        return E_FAIL;
    }

    m_textBrush.Reset();
    m_shadowBrush.Reset();

    HRESULT hr = m_renderTarget->CreateSolidColorBrush(m_setting.Color, m_textBrush.GetAddressOf());
    if (FAILED(hr))
    {
        return hr;
    }

    return m_renderTarget->CreateSolidColorBrush(m_setting.shadowColor, m_shadowBrush.GetAddressOf());
}

//-----------------------------------------------------------------------------
// DrawString: 座標指定版
//-----------------------------------------------------------------------------
// ワイド文字列を指定座標に描画する。
// shadow が true の場合は、影を描いてから本文を描く。
HRESULT DirectWrite::DrawString(const std::wstring& text,
                                DirectX::SimpleMath::Vector2 pos,
                                D2D1_DRAW_TEXT_OPTIONS options,
                                bool shadow)
{
    if (!m_renderTarget || !m_dwriteFactory || !m_textFormat)
    {
        return E_FAIL;
    }

    // 特殊改行マーカーを \n に置き換える。
    const std::wstring normalized = NormalizeText(text);

    // 文字列の配置計算結果 TextLayout を作る。
    // 同じ文字列ならキャッシュを使うので高速。
    HRESULT hr = CreateTextLayoutIfNeeded(normalized);
    if (FAILED(hr))
    {
        return hr;
    }

    return DrawCurrentTextLayout(D2D1::Point2F(pos.x, pos.y), options, shadow);
}

//-----------------------------------------------------------------------------
// DrawString: 矩形指定版
//-----------------------------------------------------------------------------
// std::string で受け取った文字列を wstring に変換して、
// 指定した四角形の中に描画する。
HRESULT DirectWrite::DrawString(const std::string& textUtf8,
                                D2D1_RECT_F rect,
                                D2D1_DRAW_TEXT_OPTIONS options,
                                bool shadow)
{
    if (!m_renderTarget || !m_textFormat || !m_textBrush)
    {
        return E_FAIL;
    }

    const std::wstring text = NormalizeText(Utf8OrAcpToWide(textUtf8));

    m_renderTarget->BeginDraw();

    if (shadow && m_shadowBrush)
    {
        const D2D1_RECT_F shadowRect = D2D1::RectF(rect.left + m_setting.shadowOffset.x,
                                                   rect.top + m_setting.shadowOffset.y,
                                                   rect.right + m_setting.shadowOffset.x,
                                                   rect.bottom + m_setting.shadowOffset.y);

        m_renderTarget->DrawText(text.c_str(),
                                  static_cast<UINT32>(text.size()),
                                  m_textFormat.Get(),
                                  shadowRect,
                                  m_shadowBrush.Get(),
                                  options);
    }

    m_renderTarget->DrawText(text.c_str(),
                              static_cast<UINT32>(text.size()),
                              m_textFormat.Get(),
                              rect,
                              m_textBrush.Get(),
                              options);

    return m_renderTarget->EndDraw();
}

//-----------------------------------------------------------------------------
// CreateTextLayoutIfNeeded
//-----------------------------------------------------------------------------
// TextLayout は「文字の並び方を計算済みにしたもの」。
// 前回と同じ文字列なら作り直さず使い回し、処理を軽くする。
HRESULT DirectWrite::CreateTextLayoutIfNeeded(const std::wstring& text)
{
    if (!m_dwriteFactory || !m_textFormat || !m_renderTarget)
    {
        return E_FAIL;
    }

    // 前回と同じ文字列なら TextLayout を作り直さない。
    // これが描画負荷を減らすキャッシュ処理。
    if (m_textLayout && m_currentText == text)
    {
        return S_OK;
    }

    m_currentText = text;
    m_textLayout.Reset();

    const D2D1_SIZE_F targetSize = m_renderTarget->GetSize();

    return m_dwriteFactory->CreateTextLayout(text.c_str(),
                                             static_cast<UINT32>(text.size()),
                                             m_textFormat.Get(),
                                             targetSize.width,
                                             targetSize.height,
                                             m_textLayout.GetAddressOf());
}

// すでに作成済みの TextLayout を実際に画面へ描画する。
// DrawString 系の最後で呼ばれる共通処理。
HRESULT DirectWrite::DrawCurrentTextLayout(D2D1_POINT_2F pos, D2D1_DRAW_TEXT_OPTIONS options, bool shadow)
{
    if (!m_renderTarget || !m_textLayout || !m_textBrush)
    {
        return E_FAIL;
    }

    m_renderTarget->BeginDraw();

    if (shadow && m_shadowBrush)
    {
        m_renderTarget->DrawTextLayout(
            D2D1::Point2F(pos.x + m_setting.shadowOffset.x, pos.y + m_setting.shadowOffset.y),
            m_textLayout.Get(),
            m_shadowBrush.Get(),
            options);
    }

    m_renderTarget->DrawTextLayout(pos, m_textLayout.Get(), m_textBrush.Get(), options);

    return m_renderTarget->EndDraw();
}

//-----------------------------------------------------------------------------
// DrawStringPartial
//-----------------------------------------------------------------------------
// RPGやノベルゲームのように、文字を1文字ずつ表示する関数。
// PartialStyle を使うと、一部の文字だけ色やフォントを変更できる。
HRESULT DirectWrite::DrawStringPartial(const std::wstring& text,
                                       DirectX::SimpleMath::Vector2 pos,
                                       bool shadow,
                                       const std::vector<PartialStyle>& styles,
                                       float delayTime,
                                       float elapsedTime,
                                       D2D1_DRAW_TEXT_OPTIONS options)
{
    if (!m_renderTarget || !m_dwriteFactory || !m_textFormat)
    {
        return E_FAIL;
    }

    const std::wstring normalized = NormalizeText(text);

    // 前回の呼び出しからの経過時間を足す。
    // これを使って「今は何文字まで表示するか」を決める。
    m_totalTime += elapsedTime;

    size_t displayCount = normalized.size();
    if (delayTime > 0.0f)
    {
        displayCount = static_cast<size_t>(m_totalTime / delayTime);
        displayCount = std::min(displayCount, normalized.size());
    }

    // 実際に今回表示する部分だけを切り出す。
    const std::wstring partialText = normalized.substr(0, displayCount);

    const bool needsNewLayout =
        !m_textLayout || m_currentText != partialText
        || !styles.empty();  // Style brushes are layout drawing effects, so rebuild when styles are supplied.

    if (needsNewLayout)
    {
        m_currentText = partialText;
        m_textLayout.Reset();

        const D2D1_SIZE_F targetSize = m_renderTarget->GetSize();
        HRESULT hr                   = m_dwriteFactory->CreateTextLayout(partialText.c_str(),
                                                       static_cast<UINT32>(partialText.size()),
                                                       m_textFormat.Get(),
                                                       targetSize.width,
                                                       targetSize.height,
                                                       m_textLayout.GetAddressOf());
        if (FAILED(hr))
        {
            return hr;
        }

        const UINT32 totalLen = static_cast<UINT32>(partialText.size());
        for (const PartialStyle& style : styles)
        {
            if (style.start >= totalLen || style.length == 0)
            {
                continue;
            }

            const UINT32 length = std::min<UINT32>(style.length, totalLen - style.start);

            // DirectWrite の範囲指定。
            // style.start 文字目から length 文字分に効果を適用する。
            const DWRITE_TEXT_RANGE range = {style.start, length};

            if (style.useFont)
            {
                const std::wstring familyName = ResolveFontFamilyName(style.font);
                if (!familyName.empty())
                {
                    // 指定範囲だけフォントを変更する。
                    hr = m_textLayout->SetFontFamilyName(familyName.c_str(), range);
                    if (FAILED(hr))
                    {
                        return hr;
                    }
                }
            }

            if (style.useColor)
            {
                ComPtr<ID2D1SolidColorBrush> brush;
                hr = m_renderTarget->CreateSolidColorBrush(style.color, brush.GetAddressOf());
                if (FAILED(hr))
                {
                    return hr;
                }

                // 指定範囲だけ色ブラシを変更する。
                // これにより「一部の文字だけ赤」などができる。
                hr = m_textLayout->SetDrawingEffect(brush.Get(), range);
                if (FAILED(hr))
                {
                    return hr;
                }
            }
        }
    }

    return DrawCurrentTextLayout(D2D1::Point2F(pos.x, pos.y), options, shadow);
}

// フォント読み込み処理の入口。
// 内部ではフォントコレクションを作り直している。
HRESULT DirectWrite::FontLoader()
{
    return RebuildFontCollection();
}

//-----------------------------------------------------------------------------
// RebuildFontCollection
//-----------------------------------------------------------------------------
// defaultフォント + 実行時に追加したフォントから、
// DirectWrite 用のカスタムフォントコレクションを再構築する。
HRESULT DirectWrite::RebuildFontCollection()
{
    if (!m_dwriteFactory || !m_fontCollectionLoader)
    {
        return E_FAIL;
    }

    // 初期フォントパスと実行時追加フォントパスをまとめ直す。
    const std::vector<std::wstring> paths = FontList::RebuildAllFontPaths();

    HRESULT hr = LoadFontFiles(paths);
    if (FAILED(hr))
    {
        return hr;
    }

    // ローダーに、今回使うフォントファイル一覧を渡す。
    m_fontCollectionLoader->SetFontFilePaths(paths);
    fontCollection.Reset();

    // 独自フォントコレクションを作成する。
    // これにより OS にインストールしていないフォントも使えるようになる。
    hr = m_dwriteFactory->CreateCustomFontCollection(m_fontCollectionLoader.Get(),
                                                     &m_collectionKey,
                                                     sizeof(m_collectionKey),
                                                     fontCollection.GetAddressOf());
    if (FAILED(hr))
    {
        return hr;
    }

    // 作ったフォントコレクションから、実際のフォント名を取り出して保存する。
    hr = RefreshFontNames(fontCollection.Get(), L"ja-jp", false);
    if (FAILED(hr))
    {
        return hr;
    }

    ResetText();
    return S_OK;
}

// 指定されたフォントファイルパス一覧を IDWriteFontFile として読み込む。
HRESULT DirectWrite::LoadFontFiles(const std::vector<std::wstring>& fontPaths)
{
    if (!m_dwriteFactory)
    {
        return E_FAIL;
    }

    m_fontFiles.clear();
    m_fontFiles.reserve(fontPaths.size());

    for (const auto& path : fontPaths)
    {
        // ファイルがなければ読み込み失敗として返す。
        if (!FileExists(path))
        {
            std::fwprintf(stderr, L"Font file not found: %s\n", path.c_str());
            return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        }

        // フォントファイルパスから IDWriteFontFile を作る。
        ComPtr<IDWriteFontFile> fontFile;
        HRESULT hr = m_dwriteFactory->CreateFontFileReference(path.c_str(), nullptr, fontFile.GetAddressOf());
        if (FAILED(hr))
        {
            std::fwprintf(stderr, L"Failed to load font file: %s\n", path.c_str());
            return hr;
        }

        m_fontFiles.emplace_back(fontFile);
    }

    return S_OK;
}

// フォント番号からフォントファミリー名を取得する。
// 範囲外なら先頭フォントを返して安全にする。
std::wstring DirectWrite::GetFontName(int index) const
{
    if (m_fontNames.empty())
    {
        return {};
    }

    if (index < 0 || index >= static_cast<int>(m_fontNames.size()))
    {
        return m_fontNames.front();
    }

    return m_fontNames[static_cast<size_t>(index)];
}

// 現在読み込まれているフォント名の数を返す。
int DirectWrite::GetFontNameNum() const
{
    return static_cast<int>(m_fontNames.size());
}

// 指定ロケールのフォントファミリー名を取得する。
HRESULT DirectWrite::GetFontFamilyName(IDWriteFontCollection* customFontCollection, std::wstring locale)
{
    return RefreshFontNames(customFontCollection, locale, false);
}

// すべてのロケール名を含めてフォントファミリー名を取得する。
HRESULT DirectWrite::GetAllFontFamilyName(IDWriteFontCollection* customFontCollection)
{
    return RefreshFontNames(customFontCollection, L"ja-jp", true);
}

//-----------------------------------------------------------------------------
// RefreshFontNames
//-----------------------------------------------------------------------------
// フォントコレクションからフォントファミリー名を取り出し、
// m_fontNames に保存する。
HRESULT DirectWrite::RefreshFontNames(IDWriteFontCollection* collection,
                                      const std::wstring& locale,
                                      bool allLocalizedNames)
{
    if (!collection)
    {
        return E_POINTER;
    }

    m_fontNames.clear();

    // フォントコレクション内にあるフォントファミリー数を取得する。
    const UINT32 familyCount = collection->GetFontFamilyCount();
    for (UINT32 i = 0; i < familyCount; ++i)
    {
        // i番目のフォントファミリーを取得する。
        ComPtr<IDWriteFontFamily> fontFamily;
        HRESULT hr = collection->GetFontFamily(i, fontFamily.GetAddressOf());
        if (FAILED(hr))
        {
            return hr;
        }

        // フォント名は言語ごとに複数持っている場合がある。
        // 例: 日本語名、英語名など。
        ComPtr<IDWriteLocalizedStrings> familyNames;
        hr = fontFamily->GetFamilyNames(familyNames.GetAddressOf());
        if (FAILED(hr))
        {
            return hr;
        }

        if (allLocalizedNames)
        {
            const UINT32 nameCount = familyNames->GetCount();
            for (UINT32 j = 0; j < nameCount; ++j)
            {
                UINT32 length = 0;
                hr            = familyNames->GetStringLength(j, &length);
                if (FAILED(hr))
                {
                    return hr;
                }

                std::wstring name(length + 1, L'\0');
                hr = familyNames->GetString(j, name.data(), length + 1);
                if (FAILED(hr))
                {
                    return hr;
                }

                if (!name.empty() && name.back() == L'\0')
                {
                    name.pop_back();
                }
                if (std::find(m_fontNames.begin(), m_fontNames.end(), name) == m_fontNames.end())
                {
                    m_fontNames.emplace_back(std::move(name));
                }
            }
        }
        else
        {
            UINT32 index = 0;
            BOOL exists  = FALSE;

            // まず指定されたロケール名でフォント名を探す。
            hr = familyNames->FindLocaleName(locale.c_str(), &index, &exists);
            if (FAILED(hr))
            {
                return hr;
            }

            if (!exists)
            {
                hr = familyNames->FindLocaleName(L"ja-jp", &index, &exists);
                if (FAILED(hr))
                {
                    return hr;
                }
            }

            if (!exists)
            {
                hr = familyNames->FindLocaleName(L"en-us", &index, &exists);
                if (FAILED(hr))
                {
                    return hr;
                }
            }

            if (!exists)
            {
                index = 0;
            }

            UINT32 length = 0;
            hr            = familyNames->GetStringLength(index, &length);
            if (FAILED(hr))
            {
                return hr;
            }

            std::wstring name(length + 1, L'\0');
            hr = familyNames->GetString(index, name.data(), length + 1);
            if (FAILED(hr))
            {
                return hr;
            }

            if (!name.empty() && name.back() == L'\0')
            {
                name.pop_back();
            }
            if (std::find(m_fontNames.begin(), m_fontNames.end(), name) == m_fontNames.end())
            {
                m_fontNames.emplace_back(std::move(name));
            }
        }
    }

    return m_fontNames.empty() ? S_FALSE : S_OK;
}

// TextLayout のキャッシュと、文字送り用の経過時間をリセットする。
void DirectWrite::ResetText()
{
    m_textLayout.Reset();
    m_currentText.clear();
    m_totalTime = 0.0f;
}

// TextLayout 内の指定範囲だけフォントを変更する。
// startChar は開始位置、length は変更する文字数。
HRESULT DirectWrite::ChangeTextFont(IDWriteTextLayout* textLayout,
                                    FontList::FontName fontName,
                                    UINT32 startChar,
                                    UINT32 length)
{
    if (!textLayout)
    {
        return E_POINTER;
    }

    const std::wstring familyName = ResolveFontFamilyName(fontName);
    if (familyName.empty())
    {
        return E_FAIL;
    }

    const DWRITE_TEXT_RANGE range = {startChar, length};
    return textLayout->SetFontFamilyName(familyName.c_str(), range);
}

// 実行中にフォントファイルを追加する。
// 成功すると追加されたフォントの番号、失敗すると -1 を返す。
int DirectWrite::AddFont(const std::wstring& fontPath)
{
    if (!FileExists(fontPath))
    {
        return -1;
    }

    const auto& defaults = FontList::GetDefaultFontPaths();
    for (size_t i = 0; i < defaults.size(); ++i)
    {
        if (defaults[i] == fontPath)
        {
            return static_cast<int>(i);
        }
    }

    auto& runtime = FontList::GetRuntimeFontPaths();
    for (size_t i = 0; i < runtime.size(); ++i)
    {
        if (runtime[i] == fontPath)
        {
            return static_cast<int>(defaults.size() + i);
        }
    }

    // 新しいフォントを実行時フォントリストへ追加する。
    runtime.emplace_back(fontPath);
    FontList::RebuildAllFontPaths();

    HRESULT hr = RebuildFontCollection();
    if (FAILED(hr))
    {
        // 追加後の再構築に失敗した場合は、追加を取り消して元に戻す。
        runtime.pop_back();
        FontList::RebuildAllFontPaths();
        RebuildFontCollection();
        return -1;
    }

    return static_cast<int>(m_fontNames.size()) - 1;
}

// enum ではなく、フォントファミリー名を直接指定してフォントを変更する。
void DirectWrite::SetFontByName(const std::wstring& familyName, FontData setting)
{
    m_setting = std::move(setting);

    if (!m_dwriteFactory || !m_renderTarget)
    {
        return;
    }

    m_textFormat.Reset();
    m_textLayout.Reset();
    m_currentText.clear();

    HRESULT hr = m_dwriteFactory->CreateTextFormat(familyName.c_str(),
                                                   fontCollection.Get(),
                                                   m_setting.fontWeight,
                                                   m_setting.fontStyle,
                                                   m_setting.fontStretch,
                                                   m_setting.fontSize,
                                                   m_setting.localeName.c_str(),
                                                   m_textFormat.GetAddressOf());

    if (FAILED(hr))
    {
        hr = m_dwriteFactory->CreateTextFormat(familyName.c_str(),
                                               nullptr,
                                               m_setting.fontWeight,
                                               m_setting.fontStyle,
                                               m_setting.fontStretch,
                                               m_setting.fontSize,
                                               m_setting.localeName.c_str(),
                                               m_textFormat.GetAddressOf());
    }

    assert(SUCCEEDED(hr) && "DirectWrite::SetFontByName failed.");
    if (FAILED(hr))
    {
        return;
    }

    m_textFormat->SetTextAlignment(m_setting.textAlignment);
    CreateBrushes();
}

// 特殊な改行マーカーを、本物の改行文字 '\n' に置き換える。
// 例: シナリオデータ内では「ワ」を改行扱いにする、など。
std::wstring DirectWrite::NormalizeText(std::wstring text) const
{
    for (wchar_t& ch : text)
    {
        if (ch == m_lineBreakMarker)
        {
            // DirectWrite が理解できる本物の改行文字に置き換える。
            ch = L'\n';
        }
    }
    return text;
}

// FontList::FontName から、DirectWrite に渡すフォントファミリー名を決定する。
// 見つからない場合は Yu Gothic UI にフォールバックする。
std::wstring DirectWrite::ResolveFontFamilyName(FontList::FontName fontName) const
{
    const int index = static_cast<int>(fontName);
    if (index >= 0 && index < static_cast<int>(m_fontNames.size()))
    {
        return m_fontNames[static_cast<size_t>(index)];
    }

    if (!m_fontNames.empty())
    {
        return m_fontNames.front();
    }

    return L"Yu Gothic UI";
}

// std::string を std::wstring に変換する。
// まず UTF-8 として試し、失敗したら Windows の既定コードページ CP_ACP として変換する。
std::wstring DirectWrite::Utf8OrAcpToWide(std::string_view text) const
{
    // まず UTF-8 として変換を試す。
    // MB_ERR_INVALID_CHARS を指定すると、不正なUTF-8を検出できる。
    std::wstring result = MultiByteToWide(CP_UTF8, MB_ERR_INVALID_CHARS, text);
    if (!result.empty() || text.empty())
    {
        return result;
    }

    // UTF-8ではなさそうな場合、Windowsの既定コードページとして変換する。
    // 古いShift-JIS系の文字列を扱うためのフォールバック。
    return MultiByteToWide(CP_ACP, 0, text);
}
