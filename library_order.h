#pragma once
// The menu swaps two six-item blocks. Applying the same mapping twice
// returns the original index. The core and all existing saves keep their IDs.
static inline int library_order(int i){
 return i>=4&&i<10?i+6:i>=10&&i<16?i-6:i;
}
