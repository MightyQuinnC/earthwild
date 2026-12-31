#pragma once
#ifdef HW_USB_DIAGNOSTICS
namespace hw {
struct UsbDiagnosticHooks {
 bool (*snapshot)(char*,unsigned)=nullptr;
 bool (*navigate)(const char*)=nullptr;
 bool (*install)()=nullptr;
};
// Local qualification only. No save export/reset, gameplay actions or secret getter.
bool usb_diagnostics_start(UsbDiagnosticHooks);
}
#endif
