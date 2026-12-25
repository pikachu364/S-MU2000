// license:BSD-3-Clause
//
// Recomposer の曲ファイル（RCP・R36・G18・G36）を、smf.h と同じ「秒 + バイト列」の並びに開く。
// 形式の決まりは doc/rcp-format.md。

#ifndef S_MU2000_RCP_H
#define S_MU2000_RCP_H

#pragma once

#include "smf.h"

namespace rcp {

// 先頭のバイト列で見分ける（拡張子は見ない）
bool is_rcp(const u8 *data, size_t size);

// 旧形式・新形式の両方を開く。だめなら false で、out は空、err に理由。
// meta の曲名はファイルのバイト列のまま（Shift_JIS のことが多い）。UTF-8 に直すのは呼ぶ側（smf::title_text）
bool load_from_memory(const u8 *data, size_t size, std::vector<smf::event> &out, std::string &err,
                      smf::song_meta *meta = nullptr);

} // namespace rcp

#endif // S_MU2000_RCP_H
