// license:BSD-3-Clause
//
// 移植が成立しているかの最小確認
#include "mame/sound/swp30.h"
#include "compat/a64asm.h"
#include "ui/bend_thinner.h"
#include "rcp.h"
#include "smf.h"
#include "ui/font_check.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

// 再生のピッチベンドの間引き（ui/bend_thinner.h）。1ms おきに 1000 個のベンドの途中に音符を挟み、
// 送った数、音符の直前に送ったベンドがその時点の最新の値か、最後の値が届くかを見る
static void check_bend_thinner()
{
	ui::bend_thinner th;
	struct sent { int to; u8 b[3]; };
	std::vector<sent> out;
	auto send = [&out](int to, const u8 *d, size_t n) {
		sent s{ to, { 0, 0, 0 } };
		for (size_t i = 0; i < n && i < 3; i++)
			s.b[i] = d[i];
		out.push_back(s);
	};
	int bends_sent = 0;
	bool note_ok = false;
	u8 latest = 0;
	for (int i = 0; i < 1000; i++) {
		const double t = i * 0.001;
		const u8 msb = u8(i & 0x7f);
		const u8 bend[3] = { 0xe0, 0x00, msb };
		th.event(0, bend, 3, t, send);
		latest = msb;
		th.tick(t, false, send);
		if (i == 500) {
			const u8 on[3] = { 0x90, 60, 100 };
			th.event(0, on, 3, t + 0.0001, send);
			// 音符の直前に出たものが、今の最新のベンド
			note_ok = out.size() >= 2 && out[out.size() - 2].b[0] == 0xe0 && out[out.size() - 2].b[2] == latest &&
			          out.back().b[0] == 0x90;
		}
	}
	th.tick(1.0, true, send);
	for (const sent &s : out)
		if (s.b[0] == 0xe0)
			bends_sent++;
	const bool last_ok = !out.empty() && out.back().b[0] == 0xe0 && out.back().b[2] == latest;
	std::printf("ピッチベンドの間引き: 1000 個 → %d 個、音符の前の高さ %s、最後の値 %s\n",
	            bends_sent, note_ok ? "合" : "NG", last_ok ? "合" : "NG");
}

// MIDI プレイヤーの土台（smf.h、イシュー #124）。小さな SMF を作って、曲名・小節と拍・頭出しの追いかけを見る。
// 3/4 拍子・テンポ 120 で始まり、2 小節目の頭（1440 tick = 1.5 秒）でテンポ 60 になる曲
static void check_smf_player()
{
	auto chunk = [](std::vector<u8> &f, const char *id, const std::vector<u8> &d) {
		f.insert(f.end(), id, id + 4);
		const u32 n = u32(d.size());
		const u8 len[4] = { u8(n >> 24), u8(n >> 16), u8(n >> 8), u8(n) };
		f.insert(f.end(), len, len + 4);
		f.insert(f.end(), d.begin(), d.end());
	};
	auto put = [](std::vector<u8> &t, u32 delta, std::initializer_list<u8> b) {
		u8 v[4];
		int n = 0;
		do { v[n++] = u8(delta & 0x7f); delta >>= 7; } while (delta);
		while (n--) t.push_back(u8(v[n] | (n ? 0x80 : 0)));
		t.insert(t.end(), b);
	};
	std::vector<u8> f, t0, t1;
	chunk(f, "MThd", { 0, 1, 0, 2, 0x01, 0xe0 });                      // format 1、2 トラック、480 tick/拍
	put(t0, 0, { 0xff, 0x03, 9, 'T', 'e', 's', 't', ' ', 'S', 'o', 'n', 'g' });
	put(t0, 0, { 0xff, 0x58, 4, 3, 2, 24, 8 });                         // 3/4
	put(t0, 0, { 0xff, 0x51, 3, 0x07, 0xa1, 0x20 });                    // 120
	put(t0, 1440, { 0xff, 0x51, 3, 0x0f, 0x42, 0x40 });                 // 60
	put(t0, 0, { 0xff, 0x2f, 0 });
	put(t1, 0, { 0xf0, 8, 0x43, 0x10, 0x4c, 0x00, 0x00, 0x7e, 0x00, 0xf7 });   // XG オン
	put(t1, 0, { 0xb0, 0, 0 });
	put(t1, 0, { 0xb0, 32, 3 });
	put(t1, 0, { 0xc0, 5 });
	put(t1, 0, { 0xb0, 7, 100 });
	put(t1, 0, { 0x90, 60, 100 });
	put(t1, 480, { 0x80, 60, 0 });
	put(t1, 0, { 0xb0, 7, 80 });
	put(t1, 0, { 0xe0, 0, 0x50 });
	put(t1, 960, { 0xc0, 10 });
	put(t1, 1440, { 0x90, 64, 100 });
	put(t1, 480, { 0x80, 64, 0 });
	put(t1, 0, { 0xff, 0x2f, 0 });
	chunk(f, "MTrk", t0);
	chunk(f, "MTrk", t1);

	std::vector<smf::event> ev;
	std::string err;
	smf::song_meta meta;
	if (!smf::load_from_memory(f.data(), f.size(), ev, err, &meta)) {
		std::printf("プレイヤーの土台: SMF が読めない（%s）\n", err.c_str());
		return;
	}
	std::printf("曲名: 「%s」\n", meta.title.c_str());
	const double at[] = { 0.1, 0.6, 1.6, 3.0, 4.6 };
	for (double sec : at) {
		int bar = 0, beat = 0;
		double bpm = 0;
		meta.bar_beat(sec, bar, beat, bpm);
		std::printf("  %.1f 秒: 小節 %d・拍 %d・テンポ %.0f\n", sec, bar, beat, bpm);
	}
	// 2.0 秒へ頭出し。音符は送らない、SysEx と音色は順に全部、ボリュームとベンドは最後の値だけ
	const std::vector<smf::event> c = smf::chase(ev, 2.0);
	int notes = 0, sysex = 0, pcs = 0, vols = 0, bends = 0, last_pc = -1, vol = -1, bank_at = -1, pc_at = -1;
	for (size_t i = 0; i < c.size(); i++) {
		const std::vector<u8> &b = c[i].bytes;
		if (b.empty())
			continue;
		const u8 st = u8(b[0] & 0xf0);
		if (b[0] == 0xf0)
			sysex++;
		else if (st == 0x90 || st == 0x80)
			notes++;
		else if (st == 0xc0) {
			pcs++;
			last_pc = b[1];
			if (pc_at < 0)
				pc_at = int(i);
		} else if (st == 0xb0 && b[1] == 7) {
			vols++;
			vol = b[2];
		} else if (st == 0xb0 && b[1] == 0 && bank_at < 0)
			bank_at = int(i);
		else if (st == 0xe0)
			bends++;
	}
	std::printf("頭出しの追いかけ（2.0 秒へ）: 音符 %d・SysEx %d・音色 %d（最後 %d）・ボリューム %d 個（値 %d）・ベンド %d・バンクが音色より先 %s\n",
	            notes, sysex, pcs, last_pc, vols, vol, bends, bank_at >= 0 && bank_at < pc_at ? "合" : "NG");
	std::printf("頭（0 秒）へ: %zu 個\n", smf::chase(ev, 0.0).size());
}

// Recomposer の曲（rcp.h）。旧形式と新形式のファイルを同じ内容で組み立て、doc/rcp-format.md から手で求めた
// 出来事の並びと比べる。食い違いだけを 1 行ずつ出す
namespace rcp_test {

constexpr int JUMP = 0x1fc;             // FC。値 1 に行き先の小節の番号を書いておく

struct item {
	int cmd, delay = 0, v1 = 0, v2 = 0;
	std::vector<u8> more{};             // 後ろに F7 の件として続ける中身
};
struct track {
	std::vector<item> items;
	int ch = 0, transpose = 0, offset = 0, mute = 0;
	int end = 0xfe;                     // 終わりの件（0 なら付けない）
	bool bad_length = false;
};
struct song {
	std::vector<track> tracks;
	int ppq = 48, bpm = 120, num = 4, den = 4, transpose = 0;
	bool no_count = false;              // トラック数の欄を 0 に
	std::vector<std::pair<int, std::vector<u8>>> user{};   // ユーザー SysEx（0〜7 番と中身）
	std::string title = "Song", tail = "";
};

constexpr size_t first_track(bool wide) { return wide ? 0xc98 : 0x586; }
constexpr size_t track_head(bool wide) { return wide ? 0x2e : 0x2c; }
constexpr size_t item_size(bool wide) { return wide ? 6 : 4; }

static std::vector<u8> build(const song &s, bool wide)
{
	std::vector<u8> f(first_track(wide), 0);
	auto text = [&f](size_t at, const std::string &t) { std::copy(t.begin(), t.end(), f.begin() + std::ptrdiff_t(at)); };
	auto num = [&f](size_t at, int v) { f[at] = u8(v); f[at + 1] = u8(v >> 8); };
	text(0, wide ? "COME ON MUSIC RECOMPOSER RCP3.0" : "RCM-PC98V2.0(C)COME ON MUSIC");
	std::fill_n(f.begin() + 0x20, 0x40, u8(' '));
	text(0x20, s.title);
	const int count = s.no_count ? 0 : int(s.tracks.size());
	if (wide) {
		num(0x208, count);
		num(0x20a, s.ppq);
		num(0x20c, s.bpm);
	} else {
		f[0x1c0] = u8(s.ppq);
		f[0x1e7] = u8(s.ppq >> 8);
		f[0x1c1] = u8(s.bpm);
		f[0x1e6] = u8(count);
	}
	f[wide ? 0x20e : 0x1c2] = u8(s.num);
	f[wide ? 0x20f : 0x1c3] = u8(s.den);
	f[wide ? 0x211 : 0x1c5] = u8(s.transpose);
	const size_t name = wide ? 0x17 : 0x18;
	for (size_t i = 0; i < 8; i++) {
		const auto at = f.begin() + std::ptrdiff_t((wide ? 0xb18 : 0x406) + i * 0x30);
		std::fill_n(at, name, u8('N'));
		std::fill_n(at + std::ptrdiff_t(name), 0x30 - name, u8(0xf7));
		for (const auto &u : s.user)
			if (u.first == int(i))
				std::copy(u.second.begin(), u.second.end(), at + std::ptrdiff_t(name));
	}
	for (const track &t : s.tracks) {
		std::vector<u8> b;
		auto put = [&b, wide](int cmd, int delay, int v1, int v2) {
			if (wide)
				b.insert(b.end(), { u8(cmd), u8(v2), u8(delay), u8(delay >> 8), u8(v1), u8(v1 >> 8) });
			else
				b.insert(b.end(), { u8(cmd), u8(delay), u8(v1), u8(v2) });
		};
		for (const item &e : t.items) {
			if (e.cmd == JUMP) {
				// 行き先の位置が入る欄は使わないので、でたらめを書く
				put(0xfc, wide ? e.v1 : e.v1 & 0xff, wide ? 0x7777 : (e.v1 >> 8 & 3) | 0xa4, 0x5a);
				continue;
			}
			put(e.cmd, e.delay, e.v1, e.v2);
			std::vector<u8> more = e.more;
			const size_t each = wide ? 5 : 2;
			while (more.size() % each)
				more.push_back(0xf7);
			for (size_t i = 0; i < more.size(); i += each) {
				b.push_back(0xf7);
				if (!wide)
					b.push_back(0);
				b.insert(b.end(), more.begin() + std::ptrdiff_t(i), more.begin() + std::ptrdiff_t(i + each));
			}
		}
		if (t.end)
			put(t.end, 0, 0, 0);
		const size_t len = t.bad_length ? 7 : track_head(wide) + b.size();
		f.push_back(u8(len));
		f.push_back(u8(len >> 8));
		if (wide)
			f.insert(f.end(), { 0, 0 });
		f.insert(f.end(), { 1, 0, u8(t.ch), u8(t.transpose), u8(t.offset), u8(t.mute) });
		f.insert(f.end(), 0x24, u8('n'));
		f.insert(f.end(), b.begin(), b.end());
	}
	f.insert(f.end(), s.tail.begin(), s.tail.end());
	return f;
}

// 「刻み 口 バイト列」を並べた文字。刻みは時刻 × 96（分解能 48・テンポ 120 のときの刻み）
static std::string text_of(const std::vector<smf::event> &ev)
{
	std::string s;
	char b[32];
	for (const smf::event &e : ev) {
		const double tick = e.time * 96.0;
		std::snprintf(b, sizeof(b), "%s%.6g%c ", s.empty() ? "" : ", ", tick, 'A' + e.port);
		s += b;
		for (u8 c : e.bytes) {
			std::snprintf(b, sizeof(b), "%02x", c);
			s += b;
		}
	}
	return s;
}

static item note(int key, int delay, int gate, int velocity = 100) { return { key, delay, gate, velocity }; }
static item mark(int value, int delay) { return { 0xeb, delay, 1, value }; }   // b0 01 value
static item order(int kind) { return { 0xf4, kind }; }

} // namespace rcp_test

static void check_rcp()
{
	using namespace rcp_test;
	int good[2] = { 0, 0 }, broken = 0, bad = 0;
	auto complain = [&bad](const char *name, bool wide, const std::string &got, const std::string &want) {
		bad++;
		std::printf("Recomposer の曲 NG（%s・%s）:\n  出た %s\n  正解 %s\n", name, wide ? "新形式" : "旧形式", got.c_str(), want.c_str());
	};
	enum { BOTH, OLD_ONLY, NEW_ONLY };
	auto expect = [&](const char *name, const song &s, const std::string &want, int which = BOTH, smf::song_meta *meta = nullptr) {
		for (int wide = 0; wide < 2; wide++) {
			if (which == (wide ? OLD_ONLY : NEW_ONLY))
				continue;
			const std::vector<u8> f = build(s, wide != 0);
			std::vector<smf::event> ev;
			std::string err;
			smf::song_meta m;
			const bool ok = rcp::is_rcp(f.data(), f.size()) && rcp::load_from_memory(f.data(), f.size(), ev, err, &m);
			const std::string got = ok ? text_of(ev) : "開けない: " + err;
			good[wide]++;
			if (got != want)
				complain(name, wide != 0, got, want);
			if (meta)
				meta[wide] = m;
		}
	};
	auto refuse_bytes = [&](const char *name, bool wide, const u8 *data, size_t size) {
		std::vector<smf::event> ev{ { 1.0, { 0x90, 60, 100 }, 0 } };
		std::string err;
		broken++;
		if (rcp::load_from_memory(data, size, ev, err) || !ev.empty() || err.empty())
			complain(name, wide, "通った " + text_of(ev), "エラー");
	};
	auto refuse = [&](const char *name, const song &s) {
		for (int wide = 0; wide < 2; wide++) {
			const std::vector<u8> f = build(s, wide != 0);
			refuse_bytes(name, wide != 0, f.data(), f.size());
		}
	};

	// ---- 頭
	smf::song_meta m[2];
	auto expect_meta = [&](const char *name, const std::string &want) {
		for (int wide = 0; wide < 2; wide++) {
			char b[64];
			std::snprintf(b, sizeof(b), " ppq%d", m[wide].ppq);
			std::string got = m[wide].title + b;
			for (const smf::sig_point &p : m[wide].sig) {
				std::snprintf(b, sizeof(b), " %d/%d@%llu", p.num, p.den, (unsigned long long)p.tick);
				got += b;
			}
			for (const smf::tempo_point &p : m[wide].tempo) {
				std::snprintf(b, sizeof(b), " %.6g=%llu:%.6g", p.time, (unsigned long long)p.tick, p.bpm);
				got += b;
			}
			if (got != want)
				complain(name, wide != 0, got, want);
		}
	};
	expect("頭", { { { { mark(1, 0) } } }, 0x160, 90, 3, 8, 0, false, {}, std::string("\x8b\xc8 A \0 ", 7) }, "0A b00101", BOTH, m);
	expect_meta("頭", "\x8b\xc8 A ppq352 3/8@0 0=0:90");
	expect("空の曲", { { { {} } }, 48, 120, 4, 3 }, "", BOTH, m);
	expect_meta("空の曲", "Song ppq48 0=0:120");

	// ---- 音符と時間
	expect("音符", { { { { note(60, 48, 24), note(62, 48, 60) } } } }, "0A 903c64, 24A 803c00, 48A 903e64, 108A 803e00");
	expect("時間を進めない命令", { { { { { 0xf5, 48 }, { 0xf6, 48, 1, 2, { 0x41, 0x42 } }, { 0xfd, 48 }, { 0xf0, 48 }, { 0xf7, 48, 1, 2 },
	                                      { 0x85, 10 }, { 0xe5, 5 }, note(60, 0, 12) } } } },
	       "15A 903c64, 27A 803c00");
	expect("つなぐ", { { { { note(60, 24, 48), note(60, 76, 48), note(62, 10, 96), note(62, 0, 5) } } } },
	       "0A 903c64, 72A 803c00, 100A 903e64, 115A 803e00");
	expect("鳴らし直す", { { { { note(60, 24, 24), note(60, 24, 24) } } } }, "0A 903c64, 24A 803c00, 24A 903c64, 48A 803c00");
	expect("長さ・強さ 0", { { { { note(60, 24, 0), note(62, 24, 24, 0), note(64, 0, 12, 0x80), note(65, 0, 12, 0xe4) } } } },
	       "48A 904164, 60A 804100");
	// 全体の移調 −2 に、+12・−5・リズム
	expect("移調", { { { { note(60, 24, 12), note(120, 24, 12), { 0xed, 0, 120, 64 } }, 0, 0x0c },
	                   { { note(60, 24, 12), { 0xed, 0, 2, 1 }, note(3, 0, 9) }, 1, 0x7b },
	                   { { note(60, 0, 12) }, 9, 0x8c } }, 48, 120, 4, 4, 0xfe },
	       "0A 904664, 0A 913564, 0A 993c64, 12A 804600, 12A 813500, 12A 893c00, 24A 907664, 24A a10701, 24A 910864, "
	       "33A 810800, 36A 807600, 48A a07640");
	expect("移調の切り詰め", { { { { note(60, 24, 12), { 0xed, 0, 100, 1 } }, 0, 0x3f }, { { note(60, 24, 12), { 0xed, 0, 100, 1 } }, 1, 0x41 } }, 48, 120, 4, 4, 100 },
	       "0A 907864, 0A 913c64, 12A 807800, 12A 813c00, 24A a07c01, 24A a15801");
	expect("チャンネルを替える", { { { { note(60, 12, 48), { 0xe6, 0, 18 }, note(62, 12, 6), { 0xe6, 0, 0 }, note(64, 12, 6), { 0xeb, 0, 7, 9 },
	                                     { 0xe6, 0, 33 }, { 0xeb, 0, 7, 9 }, { 0xe6, 0, 1 }, { 0xeb, 0, 7, 100 }, { 0xe6, 0, 0x80 }, { 0xeb, 0, 7, 8 }, { 0xe6, 0, 0x81 }, { 0xeb, 0, 7, 9 } } } } },
	       "0A 903c64, 12A 803c00, 12B 913e64, 18B 813e00, 36C b00709, 36A b00764, 36H bf0708");
	expect("チャンネルを替えるときの後始末", { { { { { 0xee, 0, 0, 0x50 }, { 0xe6, 0, 2 }, { 0xe6, 0, 1 }, note(62, 0, 50), note(60, 0, 50),
	                                                 { 0xeb, 0, 64, 127 }, mark(5, 10), { 0xe6, 0, 2 }, note(64, 5, 50), { 0xe6, 0, 0 } } } } },
	       "0A e00050, 0A 903e64, 0A 903c64, 0A b0407f, 0A b00105, 10A 803e00, 10A 803c00, 10A e00040, 10A b04000, 10A b00100, "
	       "10A 914064, 15A 814000");
	{
		track t;
		std::string on, off;
		for (int key = 0x20; key <= 0x30; key++) {
			char b[32];
			t.items.push_back(note(key, 0, 10));
			std::snprintf(b, sizeof(b), "0A 90%02x64, ", key);
			on += key == 0x30 ? "0A 802000, " + std::string(b) : b;
			std::snprintf(b, sizeof(b), "10A 80%02x00", key == 0x20 ? 0x30 : key);
			if (key < 0x30)
				off += (off.empty() ? "" : ", ") + std::string(b);
		}
		expect("17 個目の音", { { t } }, on + off);
	}
	expect("空いた置き場所", { { { { note(60, 0, 5), note(61, 5, 20), note(62, 0, 15) } } } },
	       "0A 903c64, 0A 903d64, 5A 803c00, 5A 903e64, 20A 803e00, 20A 803d00");
	expect("口", { { { { { 0xec, 0, 5 } }, 0x12 }, { { { 0xec, 0, 6 } }, 0x35 }, { { note(60, 0, 9), { 0xec, 0, 7 } }, 0xff } } }, "0B c205, 0D c506");
	expect("消音", { { { { mark(1, 0) }, 0, 0, 0, 1 }, { { mark(2, 0) }, 0, 0, 0, 2 } } }, "0A b00102");
	expect("開始のずれ", { { { { note(60, 0, 4) }, 0, 0, 10 }, { { mark(1, 20), note(62, 0, 6) }, 1, 0, 0xf6 },
	                             { { note(60, 0, 4) }, 2, 0, 0xf6 } } },
	       "0A b10101, 0A 923c64, 4A 823c00, 10A 903c64, 10A 913e64, 14A 803c00, 16A 813e00");
	expect("符号なしの開始のずれ", { { { { mark(1, 0) }, 0, 0, 150 }, { { mark(2, 0) }, 0, 0, 0xf6 } }, 48, 120, 4, 4, 0, true }, "150A b00101, 246A b00102", OLD_ONLY);
	expect("同じ時刻の順", { { { { { 0x85, 24 }, mark(1, 0) } }, { { note(60, 24, 24), note(62, 0, 24) }, 1 } } },
	       "0A 913c64, 24A b00101, 24A 813c00, 24A 913e64, 48A 813e00");
	expect("16 ビットの欄", { { { { note(60, 300, 400), { 0xeb, 0, 0x101, 1 }, mark(1, 0) } } } }, "0A 903c64, 300A b00101, 400A 803c00", NEW_ONLY);

	// ---- テンポ。120 で 48 刻み、60 で 48 刻み、240。出力なしのトラックのものも、消音のトラックのものも効く
	expect("テンポ", { { { { { 0x85, 48 }, { 0xe7, 48, 0x20 }, { 0xe7, 0, 0 }, { 0xe3, 0, 0 } }, 0xff },
	                     { { note(60, 96, 48), note(62, 0, 48) } },
	                     { { { 0x85, 96 }, { 0xe7, 0, 0x80 }, mark(1, 0), { 0xe6, 0, 1 }, mark(2, 0) }, 0, 0, 0, 1 } } },
	       "0A 903c64, 48A 803c00, 144A 903e64, 168A 803e00", BOTH, m);
	expect_meta("テンポ", "Song ppq48 4/4@0 0=0:120 0.5=48:60 1.5=96:240");
	expect("同じ刻みのテンポ", { { { { { 0xe7, 0, 0x20 }, { 0xe7, 0, 0x80 }, note(60, 0, 48) } }, { { { 0xe7, 0, 0x60 } } } } }, "0A 903c64, 32A 803c00", BOTH, m);
	expect_meta("同じ刻みのテンポ", "Song ppq48 4/4@0 0=0:180");
	expect("もとのテンポと上限", { { { { { 0x85, 192 }, { 0xe7, 0, 0x40 } } },
	                                 { { { 0xe7, 48, 0x80 }, { 0xe3, 48, 150 }, { 0xe7, 48, 0x20 }, { 0xe7, 0, 0xff } } } } }, "", BOTH, m);
	expect_meta("もとのテンポと上限", "Song ppq48 4/4@0 0=0:240 0.25=48:150 0.65=96:75 1.45=144:300 1.65=192:150");
	expect("頭のテンポの上限", { { { { { 0x85, 48 }, { 0xe7, 0, 0x20 } } } }, 48, 400 }, "", NEW_ONLY, m);
	m[0] = m[1];
	expect_meta("頭のテンポの上限", "Song ppq48 4/4@0 0=0:300 0.2=48:200");
	// なだらかな変化。2 つ目は区切りの時刻ちょうどで、前の変化を 1 回進めてから始まる
	expect("なだらかなテンポ", { { { { { 0x85, 3 }, { 0xe7, 5, 0x20, 0xff }, { 0xe7, 2, 0x80, 0xff }, mark(1, 0) } } } }, "11.9579A b00101", BOTH, m);
	expect_meta("なだらかなテンポ", "Song ppq48 4/4@0 0=0:120 0.03125=3:112.967 0.0423152=4:101.78 0.066878=6:90.0665 0.0946353=8:83.5398 0.124561=10:90.9199");
	expect("24 で割り切れない分解能", { { { { { 0xe7, 3, 0x20, 0xff }, mark(1, 0) } } }, 36 }, "4.4047A b00101", BOTH, m);
	expect_meta("24 で割り切れない分解能", "Song ppq36 4/4@0 0=0:112.967 0.0295071=2:101.78 0.0458823=3:90.0665");
	expect("なだらかな変化の終わり", { { { { { 0xe7, 96, 0x20, 0xff }, mark(1, 0) } } } }, "184.572A b00101", BOTH, m);
	for (int wide = 0; wide < 2; wide++) {
		const smf::tempo_point last = m[wide].tempo.back();
		if (m[wide].tempo.size() != 13 || last.tick != 24 || last.bpm != 60.0)
			complain("なだらかな変化の終わり", wide != 0, std::to_string(m[wide].tempo.size()) + " 点", "13 点、24 刻みで 60");
	}
	// 1.875 BPM へ。差が大きいうちは 1 回に 0.7864 秒までなので、94 刻みで着く。戻る向きも同じ
	expect("とても遅いテンポ", { { { { { 0xe7, 94, 1, 0xff }, mark(1, 2), { 0xe7, 4, 0x40, 0xff }, mark(2, 0) } } } }, "2639.64A b00101, 3022.86A b00102", BOTH, m);
	for (int wide = 0; wide < 2; wide++) {
		const std::vector<smf::tempo_point> &t = m[wide].tempo;
		if (t.size() != 51 || t[47].tick != 94 || t[47].bpm != 1.875)
			complain("とても遅いテンポ", wide != 0, std::to_string(t.size()) + " 点", "51 点、94 刻みで 1.875");
	}

	// ---- SysEx
	const std::vector<u8> gs = { 0x41, 0x10, 0x42, 0x12, 0x83, 0x80, 0x00, 0x81, 0x00, 0x84 };
	const std::string gs_reset = "f04110421240007f0041f7";
	expect("その場の SysEx", { { { { { 0x98, 12, 0x40, 0x7f, gs }, { 0x98, 12, 0, 0, { 0x43, 0x10, 0x82, 0xf7, 0x55 } },
	                                 { 0x98, 12, 0x85, 0, { 0x43, 0x80 } }, { 0x98, 12, 0, 0x86, { 0x43, 0x81 } }, { 0x98, 12, 0, 0, { 0x43, 0x90, 0x01 } },
	                                 { 0x98, 12, 0, 0, { 0xf7 } }, { 0x98, 12, 1, 2 }, { 0xfd }, { 0xf7, 9, 1, 2 }, mark(2, 0) }, 0x13 } } },
	       "0B " + gs_reset + ", 12B f0431003f7, 24B f04305f7, 36B f04306f7, 48B f0431001f7, 84B b30102");
	std::vector<u8> full;
	for (int i = 1; i <= 0x18; i++)
		full.push_back(u8(i));
	const std::string full_text = "f00102030405060708090a0b0c0d0e0f101112131415161718";
	const track user{ { { 0x90, 12, 0x40, 0x7f }, { 0x91, 12 }, { 0x97, 12 } } };
	expect("ユーザー SysEx", { { user }, 48, 120, 4, 4, 0, false, { { 0, gs }, { 7, full } } }, "0A " + gs_reset + ", 24A " + full_text + "f7");
	full.push_back(0x19);
	expect("ユーザー SysEx（25 バイト）", { { user }, 48, 120, 4, 4, 0, false, { { 0, gs }, { 7, full } } }, "0A " + gs_reset + ", 24A " + full_text + "19f7", NEW_ONLY);
	expect("ローランドの番地", { { { { { 0xde, 1, 1, 2 }, { 0xdf, 0, 0x11, 0x42 }, { 0xdd, 0, 0xc0, 0x81 }, { 0xde, 1, 0xb0, 0x82 }, { 0xdc, 0, 0x85, 0x86 } }, 4 } } },
	       "0A f04110161200100102" "6df7, 1A f0411142124001" "30020df7, 2A f04132040506f7");
	expect("ヤマハの番地", { { { { { 0xd3, 1, 1, 2 }, { 0xd0, 0, 2, 1 }, { 0xd3, 1, 3, 4 }, { 0xd1, 1, 5, 6 }, { 0xd2, 0, 0x12, 0x5a }, { 0xd1, 1, 7, 8 },
	                               { 0xd3, 1, 0x89, 0x8a }, { 0xe6, 0, 0 }, { 0xd0, 0, 5, 5 }, { 0xd2, 0, 5, 5 }, { 0xe6, 0, 1 }, { 0xd3, 1, 1, 1 } } } } },
	       "0A f043104c00000102f7, 1A f043104c02010304f7, 2A f043104c0201050672f7, 3A f043125a020107086ef7, 4A f043125a0201090af7, "
	       "5A f043125a02010101f7");
	{
		track t{ {}, 2 };
		for (int cmd = 0xc0; cmd <= 0xcf; cmd++)
			t.items.push_back({ cmd, 1, 0x85, 0x86 });
		t.items.insert(t.items.end(), { { 0xc0, 1, 5, 6 }, { 0xc5, 1, 0x45, 0x86 }, { 0xcf, 1, 0x15, 0x86 }, { 0xcf, 1, 0x58, 6 }, { 0xcf, 1, 0x18, 0x86 },
		                                 { 0xc7, 1, 5, 6 }, { 0xc9, 1, 5, 6 }, { 0xcd, 1, 5, 6 } });
		expect("ヤマハの機種別", { { t } },
		       "0A f04312090506f7, 1A f04312010506f7, 2A f04312050506f7, 3A f04312110506f7, 5A f04312150506f7, 6A f0437502100506f7, "
		       "7A f04312130506f7, 8A f04312130506f7, 9A f04312110506f7, 10A f04312107b0506f7, 11A f04312107c0506f7, 12A f043121b0506f7, "
		       "13A f04312190506f7, 14A f04312190506f7, 15A f043121a0506f7, 16A f04312080506f7, "
		       "17A f0431215450608f7, 18A f043121a150106f7, 19A f043121a580006f7, 20A f043121a1806f7, "
		       "21A f04312120506f7, 22A f04312100506f7, 23A f04312180506f7");
	}
	expect("チャンネルの命令", { { { { { 0xe1, 0, 5, 6 }, { 0xe2, 0, 5, 6 }, { 0xea, 0, 0x21 }, { 0xee, 0, 1, 0x50 }, { 0xeb, 12, 0x80, 1 }, { 0xe1, 0, 0x80, 1 },
	                                   { 0xec, 0, 10 } } } } },
	       "0A b00000, 0A b02006, 0A c005, 0A b00006, 0A b02000, 0A c005, 0A d021, 0A e00150, 12A c00a");
	expect("バンクと音色", { { { { { 0xe0, 12, 2, 5 }, { 0xe0, 12, 0x80, 5 }, { 0xe0, 0, 2, 0x80 } } } } }, "0A b00000, 0A b02002, 0A c005");
	expect("バンクと音色（16 ビット）", { { { { { 0xe0, 12, 0x102, 5 }, { 0xe0, 0, 0x8001, 5 } } } } }, "0A b00001, 0A b02002, 0A c005", NEW_ONLY);

	// ---- くり返し
	expect("F9・F8", { { { { { 0xf8, 5 }, { 0xf9, 5 }, mark(1, 10), { 0xf9 }, mark(2, 10), { 0xf8, 2 }, { 0xf8, 2 }, { 0xf9 }, mark(3, 10),
	                         { 0xf9 }, mark(4, 10), { 0xf8, 0 } } } } },
	       "0A b00101, 10A b00102, 20A b00102, 30A b00101, 40A b00102, 50A b00102, 60A b00103, 70A b00104, 80A b00104");
	expect("FC", { { { { mark(1, 10), mark(2, 10), { 0xfd }, mark(3, 10), { 0xfd }, { JUMP, 9, 0 }, { JUMP, 9, 1 }, { JUMP, 9, 2 }, mark(4, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00103, 30A b00101, 40A b00102, 50A b00103, 60A b00101, 70A b00102, 80A b00104");
	expect("FC で終わる小節", { { { { mark(1, 10), { 0xfd }, mark(2, 10), { JUMP, 0, 0 }, mark(3, 10), { 0xfd }, { JUMP, 0, 1 }, mark(4, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00101, 30A b00103, 40A b00102, 50A b00104");
	expect("FE で終わる小節", { { { { { JUMP, 0, 2 }, mark(1, 10), { 0xfd }, mark(2, 10) } } } }, "0A b00102, 10A b00101, 20A b00102");
	expect("途中の FE", { { { { { JUMP, 0, 2 }, mark(1, 10), { 0xfe }, mark(2, 10) } } } }, "0A b00101");
	expect("FC と F9・F8", { { { { { 0xf9 }, mark(1, 10), { 0xf8, 2 }, { 0xfd }, { 0xf9 }, { JUMP, 0, 0 }, { 0xf8, 2 }, mark(2, 0) } } } },
	       "0A b00101, 10A b00101, 20A b00101, 30A b00101, 40A b00101, 50A b00101, 60A b00102");
	expect("小節をまたぐ F9・F8", { { { { { 0xf9 }, mark(1, 10), { 0xfd }, mark(2, 10), { 0xf8, 2 }, { 0xfd }, { 0xf9 }, { JUMP, 0, 1 }, { 0xf8, 2 }, mark(3, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00101, 30A b00102, 40A b00102, 50A b00102, 60A b00103");

	expect("くり返した小節の F9 を次の小節で閉じる", { { { { mark(1, 10), { 0xf9 }, mark(2, 10), { 0xfd }, mark(3, 10), { 0xf8, 2 }, { 0xfd }, { JUMP, 0, 0 },
	                                                          mark(4, 10), { 0xf8, 2 }, mark(5, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00103, 30A b00102, 40A b00103, 50A b00101, 60A b00102, 70A b00104, 80A b00102, 90A b00104, 100A b00105");
	expect("6 段目の F9", { { { { { 0xf9 }, { 0xf9 }, { 0xf9 }, { 0xf9 }, { 0xf9 }, { 0xf9 }, mark(1, 10), { 0xf8, 2 }, { 0xf8, 1 }, { 0xf8, 1 }, { 0xf8, 1 },
	                              { 0xf8, 1 }, { 0xf8, 3 }, mark(2, 0) } } } }, "0A b00101, 10A b00101, 20A b00102");
	expect("行き先の無い FC", { { { { { JUMP, 0, 0 }, { JUMP, 0, 2 }, { JUMP, 0, 1 }, { JUMP, 0, 5 }, mark(1, 0) } } } }, "0A b00101");
	{
		// 0 番の小節と、1 つ前の FC を指す FC が 11 個。11 個目は 10 回でたどりきれない
		track t{ { mark(1, 10), { 0xfd } } };
		std::string want;
		for (int i = 0; i <= 10; i++) {
			t.items.push_back({ JUMP, 0, i });
			want += std::to_string(i * 10) + "A b00101, ";
		}
		t.items.push_back(mark(2, 0));
		expect("FC をたどる回数", { { t } }, want + "110A b00102");
		t.items.assign(299, { 0xfd });
		t.items.insert(t.items.end(), { mark(1, 10), { 0xfd }, { JUMP, 0, 299 }, mark(2, 0) });
		expect("256 番より後ろの小節", { { t } }, "0A b00101, 10A b00101, 20A b00102");
	}
	expect("1 番かっこ・2 番かっこ", { { { { order(1), mark(1, 10), { 0xfd }, order(2), mark(2, 10), { 0xfd }, order(2), mark(3, 10), { 0xfd }, order(2), mark(4, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00101, 30A b00103, 40A b00101, 50A b00104");
	expect("効かない F4", { { { { order(2), order(2), order(3), order(4), order(6), order(1), { 0xf9 }, mark(1, 10), order(2), order(2), { 0xf8, 1 }, mark(2, 0) } } } },
	       "0A b00101, 10A b00102");
	expect("セーニョとコーダ", { { { { mark(1, 10), order(5), mark(2, 10), { 0xfd }, order(3), mark(3, 10), { 0xfd }, order(4), mark(4, 10), order(3), order(4), mark(5, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00103, 30A b00102, 40A b00104, 50A b00105");
	expect("くり返した小節の F4", { { { { mark(1, 10), order(5), mark(2, 10), { 0xfd }, mark(3, 10), { 0xfd }, { JUMP, 0, 0 }, order(4), mark(4, 0) } } } },
	       "0A b00101, 10A b00102, 20A b00103, 30A b00101, 40A b00102, 50A b00102, 60A b00104");

	// ---- トラックの切り分け
	expect("当てにならない長さ", { { { { mark(1, 0) }, 0, 0, 0, 0, 0xfe, true }, { { mark(2, 0) }, 1, 0, 0, 0, 0xff, true } } }, "0A b00101, 0A b10102");
	expect("FF の終わりと付記", { { { { mark(1, 0) }, 0, 0, 0, 0, 0xff } }, 48, 120, 4, 4, 0, true, {}, "Song", "RCFW" + std::string(80, '\xfe') }, "0A b00101", OLD_ONLY);

	// ---- 壊れたファイル
	refuse("テンポ 0", { { { {} } }, 48, 0 });
	refuse("分解能 0", { { { {} } }, 0 });
	refuse("37 トラック", { std::vector<track>(37) });
	refuse("終わりのないトラック", { { { { mark(1, 0) }, 0, 0, 0, 0, 0 } } });
	{
		track t;
		t.items.assign(8, { 0xf9 });
		t.items.push_back(note(60, 1, 1));
		t.items.insert(t.items.end(), 8, { 0xf8, 255 });
		refuse("大きな入れ子", { { t } });
		t.items = { { 0xf9 }, { 0xf9 }, { 0xe7, 255, 0x20, 1 }, { 0xe7, 255, 0x80, 1 }, { 0xf8, 255 }, { 0xf8, 255 } };
		refuse("多すぎるテンポの変化", { { t }, 24 });
	}
	const u8 junk[4] = { 'M', 'T', 'h', 'd' };
	refuse_bytes("無いファイル", false, nullptr, 0);
	refuse_bytes("無いファイル", false, nullptr, 100);
	refuse_bytes("別のファイル", false, junk, sizeof(junk));
	// 途中で切れたファイル。トラックの中で切れたらエラー、トラックの境目か次の頭の中なら、そこまでの曲
	for (int wide = 0; wide < 2; wide++) {
		const track t{ { { 0xf9 }, note(60, 4, 4), { 0xf8, 2 }, { 0xfd }, { JUMP, 0, 0 }, { 0x98, 0, 1, 2, { 0x43, 0x83, 0x84 } } } };
		const std::vector<u8> f = build({ { t, t } }, wide != 0);
		const size_t first = first_track(wide != 0), head = track_head(wide != 0), one = (f.size() - first) / 2;
		for (size_t n = 0; n <= f.size(); n++) {
			const std::vector<u8> cut(f.begin(), f.begin() + std::ptrdiff_t(n));
			const bool want = n >= first && ((n - first) % one < head);
			std::vector<smf::event> ev;
			std::string err;
			broken++;
			if (rcp::load_from_memory(cut.data(), cut.size(), ev, err) != want || (!want && (!ev.empty() || err.empty())))
				complain("途中で切れたファイル", wide != 0, std::to_string(n) + " バイトで逆の結果", want ? "開ける" : "エラー");
		}
	}
	std::printf("Recomposer の曲: 旧形式 %d 件・新形式 %d 件・壊れたファイル %d 件、食い違い %d\n", good[0], good[1], broken, bad);
}

// 文字ファイルを読めるかの確かめ（ui/font_check.h、issue #135）。表の並びだけの小さな書体を作って試す:
// glyf の書体・CFF の書体は通り、CFF2 だけの書体（可変フォント）・cmap に Unicode の表が無い書体・
// 束（TTC）の無い番号・ごみは通らない
static void check_font_parses()
{
	auto be16 = [](std::vector<u8> &v, u32 x) { v.push_back(u8(x >> 8)); v.push_back(u8(x)); };
	auto be32 = [](std::vector<u8> &v, u32 x) { v.push_back(u8(x >> 24)); v.push_back(u8(x >> 16)); v.push_back(u8(x >> 8)); v.push_back(u8(x)); };
	// 表の名前の並びと、cmap の（platform, encoding）から書体を作る
	auto make = [&](const char *magic, std::initializer_list<const char *> names, u32 platform, u32 encoding) {
		std::vector<u8> f(magic, magic + 4);
		be16(f, u32(names.size()));
		be16(f, 0); be16(f, 0); be16(f, 0);
		const u32 data = 12 + u32(names.size()) * 16;
		u32 at = data;
		for (const char *nm : names) {
			f.insert(f.end(), nm, nm + 4);
			be32(f, 0);
			be32(f, at);
			be32(f, 16);
			at += 16;
		}
		for (const char *nm : names) {
			std::vector<u8> t(16, 0);
			if (!std::strncmp(nm, "cmap", 4)) {
				t = { 0, 0, 0, 1, u8(platform >> 8), u8(platform), u8(encoding >> 8), u8(encoding), 0, 0, 0, 12, 0, 0, 0, 0 };
			}
			f.insert(f.end(), t.begin(), t.end());
		}
		return f;
	};
	const char ttf[4] = { 0, 1, 0, 0 };
	const std::vector<u8> glyf = make(ttf, { "cmap", "glyf", "head", "hhea", "hmtx", "loca" }, 3, 1);
	const std::vector<u8> cff = make("OTTO", { "CFF ", "cmap", "head", "hhea", "hmtx" }, 3, 10);
	const std::vector<u8> cff2 = make("OTTO", { "CFF2", "cmap", "head", "hhea", "hmtx" }, 3, 1);
	const std::vector<u8> symbol = make(ttf, { "cmap", "glyf", "head", "hhea", "hmtx", "loca" }, 3, 0);
	const std::vector<u8> noloca = make(ttf, { "cmap", "glyf", "head", "hhea", "hmtx" }, 0, 3);
	// 束: 2 つ目に glyf の書体を入れる（1 つ目は CFF2）。番地は束の頭から
	std::vector<u8> ttc = { 't', 't', 'c', 'f', 0, 1, 0, 0, 0, 0, 0, 2 };
	be32(ttc, 20);
	be32(ttc, 20 + u32(cff2.size()));
	auto append = [&](const std::vector<u8> &font) {
		const u32 base = u32(ttc.size());
		std::vector<u8> g = font;
		const u32 tables = u32(g[4]) << 8 | g[5];
		for (u32 i = 0; i < tables; i++) {
			const u32 e = 12 + i * 16 + 8;
			const u32 off = (u32(g[e]) << 24 | u32(g[e + 1]) << 16 | u32(g[e + 2]) << 8 | g[e + 3]) + base;
			g[e] = u8(off >> 24); g[e + 1] = u8(off >> 16); g[e + 2] = u8(off >> 8); g[e + 3] = u8(off);
		}
		ttc.insert(ttc.end(), g.begin(), g.end());
	};
	append(cff2);
	append(glyf);
	const std::vector<u8> junk(64, 0x55);
	std::printf("文字ファイルを読めるか: glyf %d・CFF %d・CFF2 だけ %d・Unicode の表なし %d・loca なし %d・束の 1 つ目 %d・2 つ目 %d・無い番号 %d・ごみ %d・途中で切れた %d\n",
	            ui::font_parses(glyf.data(), glyf.size()), ui::font_parses(cff.data(), cff.size()), ui::font_parses(cff2.data(), cff2.size()),
	            ui::font_parses(symbol.data(), symbol.size()), ui::font_parses(noloca.data(), noloca.size()),
	            ui::font_parses(ttc.data(), ttc.size(), 0), ui::font_parses(ttc.data(), ttc.size(), 1), ui::font_parses(ttc.data(), ttc.size(), 2),
	            ui::font_parses(junk.data(), junk.size()), ui::font_parses(glyf.data(), 40));
}

int main()
{
	std::vector<u8>  wave(64 * 1024 * 1024, 0);   // 波形 ROM 相当のダミー
	std::vector<u16> sintab(0x8000, 0);

	swp30_device swp;
	swp.set_wave_rom(wave.data(), wave.size());
	swp.set_sintab(sintab.data(), sintab.size());
	swp.reset();

	// レジスタの読み書きが素通しできるか（ピッチ = slot 0x11）
	swp.write16(0 * 0x40 + 0x11, 0x1234);
	u16 back = swp.read16(0 * 0x40 + 0x11);
	std::printf("ピッチレジスタ 書き 0x1234 -> 読み 0x%04x  %s\n",
	            back, back == 0x1234 ? "一致" : "不一致");

	// 1 サンプル回してみる（無音のはず）
	s32 l = 0, r = 0;
	for (int i = 0; i < 100; i++) swp.run_sample(l, r);
	std::printf("100 サンプル実行  最後の出力 L=%d R=%d\n", l, r);

	// 乱数が MAME と同じ数列か
	// printf の引数は評価順が未規定。1 個ずつ取り出さないと順序が入れ替わる
	std::printf("乱数 1〜3 個目:");
	for (int i = 0; i < 3; i++) std::printf(" %08x", swp.machine().rand());
	std::printf("\n");

	// MEG の JIT が機械語で書いたリバーブ RAM の詰め方・戻し方と係数の広げ方（m1_expand）が、C++ の関数と全部の入力で同じか
	std::printf("MEG の JIT のリバーブ RAM の詰め方と戻し方・係数の広げ方: 食い違い %llu\n",
	            (unsigned long long)swp30_device::meg_jit_selftest());

	// aarch64 emitter selftest: every primitive the arm64 JIT uses, executed
	// on this CPU and compared against plain C++ (a64asm.cpp; 0 on x86-64 builds)
	std::printf("a64 emitter selftest: %llu mismatch(es)\n", (unsigned long long)a64::selftest());

	check_bend_thinner();
	check_smf_player();
	check_rcp();
	check_font_parses();

	// Roland の液晶のデータ（F0 41 10 45 12）だけを抜き、GS リセット（F0 41 10 42 12）と XG（F0 43）は通す
	{
		ui::bend_thinner th;
		int passed = 0;
		auto send = [&passed](int, const u8 *, size_t) { passed++; };
		const u8 disp[] = { 0xf0, 0x41, 0x10, 0x45, 0x12, 0x10, 0x00, 0x00, 0x48, 0x49, 0x0f, 0xf7 };
		const u8 gs[]   = { 0xf0, 0x41, 0x10, 0x42, 0x12, 0x40, 0x00, 0x7f, 0x00, 0x41, 0xf7 };
		const u8 xg[]   = { 0xf0, 0x43, 0x10, 0x4c, 0x00, 0x00, 0x7e, 0x00, 0xf7 };
		th.event(0, disp, sizeof(disp), 0.0, send);
		th.event(0, gs, sizeof(gs), 0.0, send);
		th.event(0, xg, sizeof(xg), 0.0, send);
		std::printf("Roland の液晶のデータを抜く: 抜いた %zu・通した %d（GS リセットと XG）\n", th.dropped(), passed);
	}
	return 0;
}
