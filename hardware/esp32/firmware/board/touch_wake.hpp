#pragma once
namespace hw {
struct TouchWakeGate {
 bool waiting=false;
 void arm(){waiting=true;}
 bool suppress(bool pressed){if(!waiting)return false;if(!pressed)waiting=false;return true;}
};
}
