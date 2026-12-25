#include "native_folder_dialog.hpp"

#include <QDir>
#include <QFileInfo>

#ifdef Q_OS_WIN
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>
#endif

namespace sprite_sheet_gen {

#ifdef Q_OS_WIN

namespace {

constexpr DWORD kPickCurrentFolderButton = 1001;

// 该目录（非递归）下是否有 .png 文件（后缀大小写不敏感）。
bool folderHasPng(const QString& dir) {
    const QFileInfoList files = QDir(dir).entryInfoList(QDir::Files);
    for (const QFileInfo& info : files) {
        if (info.suffix().compare(QStringLiteral("png"), Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

QString shellItemPath(IShellItem* item) {
    PWSTR raw = nullptr;
    QString result;
    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &raw)) && raw != nullptr) {
        result = QString::fromWCharArray(raw);
        CoTaskMemFree(raw);
    }
    return result;
}

// 列表里当前选中项（第一项）的路径；没有选中项时返回空。
QString selectedItemPath(IFileDialog* dialog) {
    QString result;
    IFileOpenDialog* open_dialog = nullptr;
    if (dialog != nullptr &&
        SUCCEEDED(dialog->QueryInterface(IID_IFileOpenDialog, reinterpret_cast<void**>(&open_dialog))) &&
        open_dialog != nullptr) {
        IShellItemArray* items = nullptr;
        if (SUCCEEDED(open_dialog->GetSelectedItems(&items)) && items != nullptr) {
            DWORD count = 0;
            items->GetCount(&count);
            if (count >= 1) {
                IShellItem* item = nullptr;
                if (SUCCEEDED(items->GetItemAt(0, &item)) && item != nullptr) {
                    result = shellItemPath(item);
                    item->Release();
                }
            }
            items->Release();
        }
        open_dialog->Release();
    }
    return result;
}

// 当前正在浏览的目录。
QString currentFolderPath(IFileDialog* dialog) {
    QString result;
    if (dialog != nullptr) {
        IShellItem* folder = nullptr;
        if (SUCCEEDED(dialog->GetFolder(&folder)) && folder != nullptr) {
            result = shellItemPath(folder);
            folder->Release();
        }
    }
    return result;
}

// 拦截「选择文件夹」点击：把当前选中项（文件夹 → 其本身；文件 → 所在目录）记下来并直接关闭对话框，
// 避免默认行为（在打开文件对话框里对文件夹点确定 = 进入该文件夹）。
// 自定义按钮的点击事件来自单独的 IFileDialogControlEvents，所以两个事件接口都要实现。
class FolderPickEvents : public IFileDialogEvents, public IFileDialogControlEvents {
public:
    explicit FolderPickEvents(IFileDialog* dialog, HWND owner) : dialog_(dialog), owner_(owner), ref_(1) {
        if (dialog_ != nullptr) {
            dialog_->AddRef();
        }
    }

    QString chosen;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (ppv == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IFileDialogEvents)) {
            *ppv = static_cast<IFileDialogEvents*>(this);
            AddRef();
            return S_OK;
        }
        if (IsEqualIID(riid, IID_IFileDialogControlEvents)) {
            *ppv = static_cast<IFileDialogControlEvents*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&ref_));
    }

    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG remaining = static_cast<ULONG>(InterlockedDecrement(&ref_));
        if (remaining == 0) {
            delete this;
        }
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE OnFileOk(IFileDialog* pfd) override {
        chosen = selectedItemPath(pfd);

        if (chosen.isEmpty()) {
            // 没有可识别的选中项（例如用户只是在文件名框里敲了路径回车）：交给对话框默认行为。
            return S_OK;
        }

        // 选中的是文件夹（或文件所在目录）里没有 PNG 时：提示并留在对话框里。
        const QFileInfo info(chosen);
        const QString candidate_dir = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
        if (!folderHasPng(candidate_dir)) {
            chosen.clear();
            showNoPngMessage();
            return S_FALSE; // 不关闭对话框
        }

        pfd->Close(S_OK);
        return S_FALSE; // 阻止默认的「关闭并返回」/「进入文件夹」
    }

    HRESULT STDMETHODCALLTYPE OnFolderChanging(IFileDialog* /*pfd*/, IShellItem* /*psiFolder*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnFolderChange(IFileDialog* /*pfd*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnSelectionChange(IFileDialog* /*pfd*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnShareViolation(IFileDialog* /*pfd*/, IShellItem* /*psi*/,
                                               FDE_SHAREVIOLATION_RESPONSE* /*pResponse*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnTypeChange(IFileDialog* /*pfd*/) override {
        return S_OK;
    }

    // —— IFileDialogControlEvents：自定义「选择文件夹」按钮 ——
    // 把当前正在浏览的目录作为结果返回（不依赖列表里的选中项）。
    HRESULT STDMETHODCALLTYPE OnButtonClicked(IFileDialogCustomize* /*pfdc*/, DWORD dwIDCtl) override {
        if (dwIDCtl == kPickCurrentFolderButton && dialog_ != nullptr) {
            // 优先用列表里选中的项：选中子文件夹就用它（在上一级直接选好目标文件夹也能确认）；
            // 没有选中项（或选中项是普通文件）时，取当前正在浏览的目录。
            QString candidate = selectedItemPath(dialog_);
            if (!candidate.isEmpty() && !QFileInfo(candidate).isDir()) {
                candidate.clear();
            }
            if (candidate.isEmpty()) {
                candidate = currentFolderPath(dialog_);
            }
            if (!candidate.isEmpty() && folderHasPng(candidate)) {
                chosen = candidate;
                dialog_->Close(S_OK);
            } else if (!candidate.isEmpty()) {
                // 没有 PNG：提示并保持对话框打开，用户可继续选。
                showNoPngMessage();
            }
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE OnItemSelected(IFileDialogCustomize* /*pfdc*/, DWORD /*dwIDCtl*/, DWORD /*dwIDItem*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnCheckButtonToggled(IFileDialogCustomize* /*pfdc*/, DWORD /*dwIDCtl*/, WINBOOL /*bChecked*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnControlActivating(IFileDialogCustomize* /*pfdc*/, DWORD /*dwIDCtl*/) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnOverwrite(IFileDialog* /*pfd*/, IShellItem* /*psi*/,
                                         FDE_OVERWRITE_RESPONSE* /*pResponse*/) override {
        return S_OK;
    }

private:
    ~FolderPickEvents() {
        if (dialog_ != nullptr) {
            dialog_->Release();
        }
    }

    void showNoPngMessage() const {
        HWND owner = owner_ != nullptr ? owner_ : GetActiveWindow();
        MessageBoxW(owner, L"这个文件夹里没有 PNG 图片。", L"没有 PNG", MB_OK | MB_ICONINFORMATION);
    }

    IFileDialog* dialog_;
    HWND owner_;
    LONG ref_;
};

} // namespace

QString pickFolderShowingPngFiles(const QString& title, const QString& start_dir, void* owner_hwnd) {
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    const bool need_uninit = SUCCEEDED(init);

    QString folder;

    IFileOpenDialog* dialog = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog,
                                   reinterpret_cast<void**>(&dialog))) &&
        dialog != nullptr) {
        DWORD options = 0;
        if (SUCCEEDED(dialog->GetOptions(&options))) {
            // 故意不加 FOS_PICKFOLDERS：让文件夹里的 PNG 文件可见。
            options = (options | FOS_FORCEFILESYSTEM) & ~FOS_PICKFOLDERS;
            dialog->SetOptions(options);
        }
        dialog->SetTitle(title.toStdWString().c_str());

        // 自定义按钮「选择文件夹」：点文件夹/确定会进入该目录（Windows 默认），
        // 进去看到 PNG 后点这个按钮即把当前目录作为结果返回。
        IFileDialogCustomize* customize = nullptr;
        if (SUCCEEDED(dialog->QueryInterface(IID_IFileDialogCustomize, reinterpret_cast<void**>(&customize))) &&
            customize != nullptr) {
            customize->StartVisualGroup(2, L"");
            customize->AddPushButton(kPickCurrentFolderButton, L"选择文件夹");
            customize->EndVisualGroup();
            customize->Release();
        }

        const COMDLG_FILTERSPEC spec[] = {{L"PNG 图片", L"*.png"}};
        dialog->SetFileTypes(1, spec);
        dialog->SetFileTypeIndex(1);

        if (!start_dir.isEmpty()) {
            IShellItem* start_item = nullptr;
            const QString native_start = QDir::toNativeSeparators(start_dir);
            if (SUCCEEDED(SHCreateItemFromParsingName(native_start.toStdWString().c_str(), nullptr,
                                                      IID_IShellItem, reinterpret_cast<void**>(&start_item))) &&
                start_item != nullptr) {
                dialog->SetFolder(start_item);
                start_item->Release();
            }
        }

        auto* events = new FolderPickEvents(dialog, reinterpret_cast<HWND>(owner_hwnd));
        DWORD cookie = 0;
        const bool advised = SUCCEEDED(dialog->Advise(events, &cookie));

        const HRESULT shown = dialog->Show(reinterpret_cast<HWND>(owner_hwnd));

        if (advised) {
            dialog->Unadvise(cookie);
        }

        folder = events->chosen;
        if (folder.isEmpty() && SUCCEEDED(shown)) {
            IShellItem* result = nullptr;
            if (SUCCEEDED(dialog->GetResult(&result)) && result != nullptr) {
                folder = shellItemPath(result);
                result->Release();
            }
        }

        dialog->Release();
        events->Release();
    }

    if (need_uninit) {
        CoUninitialize();
    }

    if (folder.isEmpty()) {
        return {};
    }
    const QFileInfo info(folder);
    if (info.isDir()) {
        return info.absoluteFilePath();
    }
    return info.absolutePath();
}

#else

QString pickFolderShowingPngFiles(const QString& /*title*/, const QString& /*start_dir*/, void* /*owner_hwnd*/) {
    return {};
}

#endif

} // namespace sprite_sheet_gen
