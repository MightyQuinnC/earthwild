#pragma once
namespace hw {
// Construct while the game task owns the GUI lock. Storage remains synchronous
// and confirmed; only the display lock is yielded. The UI blocks mutations until
// the lock is regained, including every early error return.
class GuiStorageYield {
 bool yielded_;void (*lock_)();void (*finish_)();
public:
 GuiStorageYield(bool (*begin)(),void (*unlock)(),void (*lock)(),void (*finish)()):yielded_(begin()),lock_(lock),finish_(finish){if(yielded_)unlock();}
 ~GuiStorageYield(){if(yielded_){lock_();finish_();}}
 GuiStorageYield(const GuiStorageYield&)=delete;GuiStorageYield& operator=(const GuiStorageYield&)=delete;
};
}
