// license:BSD-3-Clause
//
// Recomposer の曲ファイルの読み込み。形式の決まりは doc/rcp-format.md。
// smf.o を繋がない道具にも入るので、smf.cpp の関数は呼ばない（型だけ使う）。

#include "compat/cli_text.h"
#include "rcp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace rcp {

namespace {

// ---- 形式ごとの違い

struct layout {
	const char *magic;
	bool   wide;              // 新形式（1 件 6 バイト、数の欄が 16 ビット）
	size_t item;              // 1 件の長さ
	size_t track_head;        // トラックの頭（長さの欄を含む）
	size_t length_size;       // そのうち長さの欄
	size_t meter;             // 拍子の分子（次が分母）
	size_t transpose;
	size_t user_sysex;
	size_t user_name;         // ユーザー SysEx 30h バイトのうち名前の分
	size_t first_track;
};

constexpr layout OLD_LAYOUT{ "RCM-PC98V2.0(C)COME ON MUSIC", false, 4, 0x2c, 2, 0x1c2, 0x1c5, 0x406, 0x18, 0x586 };
constexpr layout NEW_LAYOUT{ "COME ON MUSIC RECOMPOSER RCP3.0", true, 6, 0x2e, 4, 0x20e, 0x211, 0xb18, 0x17, 0xc98 };

constexpr size_t TITLE_AT = 0x20, TITLE_SIZE = 0x40;
constexpr size_t USER_SYSEX_SIZE = 0x30;
constexpr int    MAX_TRACKS = 36;

// 歯止め。1 トラックで処理する件の数と、曲全体の出来事の数
constexpr u32    MAX_STEPS = 1u << 19;
constexpr size_t MAX_EVENTS = size_t(1) << 20;

constexpr size_t MAX_LOOPS = 5;         // F9 の入れ子
constexpr int    MAX_HOPS = 10;         // FC の行き先をたどる回数
constexpr double MAX_BPM = 300.0;
constexpr double MAX_APPROACH = 0.7864; // なだらかな変化の 1 回で見る差の上限（4 分音符の秒数）

const layout *find_layout(const u8 *data, size_t size)
{
	if (!data)
		return nullptr;
	for (const layout *l : { &OLD_LAYOUT, &NEW_LAYOUT }) {
		const size_t n = std::strlen(l->magic);
		if (size >= n && !std::memcmp(data, l->magic, n))
			return l;
	}
	return nullptr;
}

u16 le16(const u8 *p) { return u16(p[0] | (p[1] << 8)); }
u32 le32(const u8 *p) { return u32(le16(p)) | (u32(le16(p + 2)) << 16); }

// ---- 曲の頭とトラックの切り分け

struct track_ref {
	const u8 *head;           // 長さの欄の直後
	const u8 *items;
	size_t    count;
};

struct song {
	const layout *form;
	const u8 *data;
	int ppq, bpm, num, den, transpose;
	bool wide_offset = false;           // 開始のずれを符号なしと読む
	std::vector<track_ref> tracks;
};

bool is_end(u8 command) { return command >= 0xfe; }

bool fail(std::string &err, const char *text)
{
	err = text;
	return false;
}

bool fail_too_long(std::string &err)
{
	return fail(err, CLI_T("The Recomposer file is too long when its repeats are played out",
	                       "Recomposer のファイルのくり返しが多すぎる"));
}

// pos のトラックを切り出す。だめなら長さ 0
size_t cut_track(const layout &f, const u8 *data, size_t size, size_t pos, track_ref &t)
{
	const u8 *p = data + pos;
	const size_t rest = size - pos;
	t.head = p + f.length_size;
	t.items = p + f.track_head;

	const size_t written = f.wide ? size_t(le32(p)) : size_t(le16(p));
	if (written <= rest && written >= f.track_head + f.item && (written - f.track_head) % f.item == 0 &&
	    is_end(p[written - f.item])) {
		t.count = (written - f.track_head) / f.item;
		return written;
	}
	// 長さが当てにならないときは、最初の終わりの件まで
	const size_t whole = (rest - f.track_head) / f.item;
	for (size_t i = 0; i < whole; i++)
		if (is_end(t.items[i * f.item])) {
			t.count = i + 1;
			return f.track_head + t.count * f.item;
		}
	return 0;
}

bool read_song(const u8 *data, size_t size, song &s, std::string &err)
{
	const layout *f = find_layout(data, size);
	if (!f)
		return fail(err, CLI_T("This does not look like a Recomposer file", "Recomposer のファイルではないらしい"));
	if (size < f->first_track)
		return fail(err, CLI_T("The Recomposer file is cut short", "Recomposer のファイルが途中で切れている"));

	int tracks;
	s.form = f;
	s.data = data;
	if (f->wide) {
		tracks = le16(data + 0x208);
		s.ppq = le16(data + 0x20a);
		s.bpm = le16(data + 0x20c);
	} else {
		tracks = data[0x1e6];
		s.ppq = data[0x1c0] | (data[0x1e7] << 8);
		s.bpm = data[0x1c1];
	}
	const bool unsaid = !f->wide && tracks == 0;
	if (unsaid)
		tracks = 18;
	s.num = data[f->meter];
	s.den = data[f->meter + 1];
	s.transpose = s8(data[f->transpose]);
	if (!s.ppq || !s.bpm)
		return fail(err, CLI_T("The Recomposer file has no tempo or time base", "Recomposer のファイルのテンポか分解能が 0"));
	if (tracks > MAX_TRACKS)
		return fail(err, CLI_T("Too many tracks in the Recomposer file", "Recomposer のファイルのトラックが多すぎる"));

	size_t pos = f->first_track;
	for (int i = 0; i < tracks; i++) {
		if (size - pos < f->track_head || !std::memcmp(data + pos, "RCFW", 4))
			break;
		track_ref t{};
		const size_t used = cut_track(*f, data, size, pos, t);
		if (!used)
			return fail(err, CLI_T("A track in the Recomposer file has no end", "Recomposer のファイルのトラックに終わりがない"));
		pos += used;
		const int offset = s8(t.head[4]);
		if (unsaid && (offset < -99 || offset > 99))
			s.wide_offset = true;
		s.tracks.push_back(t);
	}
	return true;
}

// ---- 演奏

struct timed {
	s64 tick;
	smf::event ev;            // time は並べたあとに入れる
};
struct tempo_change {
	s64 tick;
	bool base;                // もとのテンポを替える（E3）。偽なら倍率（E7）
	u16 value;
	u8  speed;                // E7 の値 2。0 ならすぐ
};
struct performance {
	std::vector<timed> events;
	std::vector<tempo_change> tempo;
	bool full() const { return events.size() + tempo.size() >= MAX_EVENTS; }
};

struct item {
	u8  cmd;
	u16 delay;
	u16 v1;
	u8  v2;
};

// 番地で書く形の SysEx（ローランド・ヤマハ）の、トラックごとに覚える値
struct address_memory { u8 device, model, high, mid; };

class track_player
{
public:
	track_player(const song &s, const track_ref &t, performance &out);
	bool run(std::string &err);

private:
	struct sounding { s64 off = 0; u8 key = 0; };           // off が 0 なら空き
	struct place { size_t item = 0, next_bar = 0; };        // 次に読む件と、この小節が終わったら進む小節
	struct loop { place start; u32 passes; };

	item at(size_t i) const;
	s64 tick() const { return std::max<s64>(m_now, 0); }    // 負の時刻は 0 に寄せる
	void send(s64 tick, std::vector<u8> bytes);
	void send(std::vector<u8> bytes) { if (m_audible) send(tick(), std::move(bytes)); }
	void silence(sounding &n, s64 tick);
	void release_until(s64 tick);
	int transposed(int key) const;
	void note(const item &e);
	void command(const item &e, size_t index);
	void yamaha_model(const item &e);
	void set_output(int number);
	void leave_channel();
	void bank_program(u8 msb, u8 lsb, u8 program);
	void sysex(const std::vector<u8> &body, const item &e);
	std::vector<u8> user_sysex(int number) const;
	std::vector<u8> inline_sysex(size_t index) const;
	void find_bars();
	place enter_bar(size_t bar) const;
	void order_mark(int kind);

	const song &m_song;
	const track_ref &m_track;
	performance &m_out;

	s64  m_now = 0;                     // 開始のずれで負にもなる
	bool m_muted = false;
	bool m_audible = false;             // 消音か出力なしなら偽
	u8   m_port = 0, m_ch = 0;
	int  m_transpose[2] = { 0, 0 };     // 全体、トラックの順に足す
	address_memory m_roland{ 0x10, 0x16, 0x00, 0x10 };
	address_memory m_yamaha{ 0x10, 0x4c, 0x00, 0x00 };

	std::array<sounding, 16> m_notes;   // 音の置き場所
	u8 m_bend_low = 0, m_bend_high = 0x40, m_hold = 0, m_modulation = 0;    // 最後に送った値

	std::vector<size_t> m_bars;         // 小節の頭の件
	place m_place;
	std::vector<loop> m_loops;

	// F4 の印
	place  m_ending_start, m_ending_exit, m_segno, m_coda;
	bool   m_ending = false;            // 始まりの印があった
	size_t m_ending_depth = 0;
	int    m_ending_passes = 0;         // かっこの印。0 = まだ、1 = 次は戻る、2 = 次は出口へ
	bool   m_can_ds = false, m_can_coda = false;
};

track_player::track_player(const song &s, const track_ref &t, performance &out)
	: m_song(s), m_track(t), m_out(out)
{
	const u8 *h = t.head;
	m_muted = h[5] & 1;
	set_output(h[2] & 0x80 ? 0 : h[2] + 1);
	if (!(h[3] & 0x80)) {
		m_transpose[0] = std::clamp(s.transpose, -36, 36);
		m_transpose[1] = std::clamp(h[3] & 0x40 ? h[3] - 0x80 : int(h[3]), -36, 36);
	}
	m_now = s.wide_offset ? s64(h[4]) : s64(s8(h[4]));
	find_bars();
}

item track_player::at(size_t i) const
{
	const u8 *p = m_track.items + i * m_song.form->item;
	if (m_song.form->wide)
		return { p[0], le16(p + 2), le16(p + 4), p[1] };
	return { p[0], p[1], p[2], p[3] };
}

// 0 = 出力なし、1 から = 口 × 16 + ch + 1
void track_player::set_output(int number)
{
	m_audible = !m_muted && number > 0;
	if (number <= 0)
		return;
	m_port = u8((number - 1) / 16);
	m_ch = u8((number - 1) % 16);
}

void track_player::send(s64 tick, std::vector<u8> bytes)
{
	m_out.events.push_back({ tick, { 0.0, std::move(bytes), m_port } });
}

void track_player::silence(sounding &n, s64 tick)
{
	send(tick, { u8(0x80 | m_ch), n.key, 0 });
	n.off = 0;
}

// tick までに消える音を、消える順（同じ時刻なら置き場所の順）に消す
void track_player::release_until(s64 tick)
{
	for (;;) {
		s64 first = std::numeric_limits<s64>::max();
		for (const sounding &n : m_notes)
			if (n.off)
				first = std::min(first, n.off);
		if (first > tick || first == std::numeric_limits<s64>::max())
			return;
		for (sounding &n : m_notes)
			if (n.off == first)
				silence(n, first);
	}
}

// チャンネルを替える前の後始末。鳴っている音があるときだけ
// （だから、鳴っている音の口とチャンネルはいつも今のものと同じ）
void track_player::leave_channel()
{
	if (std::none_of(m_notes.begin(), m_notes.end(), [](const sounding &n) { return n.off != 0; }))
		return;
	for (sounding &n : m_notes)
		if (n.off)
			silence(n, tick());
	if (m_bend_low != 0 || m_bend_high != 0x40)
		send({ u8(0xe0 | m_ch), 0, 0x40 });
	if (m_hold >= 2)
		send({ u8(0xb0 | m_ch), 64, 0 });
	if (m_modulation >= 1)
		send({ u8(0xb0 | m_ch), 1, 0 });
	m_bend_low = m_hold = m_modulation = 0;
	m_bend_high = 0x40;
}

// 足すたびに、外れたら 12 ずつ動かして 0〜127 に戻す
int track_player::transposed(int key) const
{
	for (int t : m_transpose) {
		key += t;
		while (key < 0) key += 12;
		while (key > 127) key -= 12;
	}
	return key;
}

void track_player::note(const item &e)
{
	const u8 key = u8(transposed(e.cmd)), velocity = e.v2 & 0x7f;
	if (!m_audible || !e.v1 || !velocity)
		return;
	const s64 off = tick() + e.v1;
	for (sounding &n : m_notes)
		if (n.off && n.key == key) {        // 鳴っている同じ高さの音は、消える時刻だけ替える
			n.off = off;
			return;
		}
	auto slot = std::find_if(m_notes.begin(), m_notes.end(), [](const sounding &n) { return !n.off; });
	if (slot == m_notes.end()) {
		slot = m_notes.begin();
		silence(*slot, tick());
	}
	send({ u8(0x90 | m_ch), key, velocity });
	*slot = { off, key };
}

// 0〜127 の数を足して 128 で割り切れるようにする（ローランドの検査値）
u8 checksum(u32 sum) { return u8((0x80 - (sum & 0x7f)) & 0x7f); }

// C0〜CF。値は下位 7 ビット
void track_player::yamaha_model(const item &e)
{
	const u8 a = e.v1 & 0x7f, b = e.v2 & 0x7f, dev = u8(0x10 | m_ch);
	const u8 top = (e.v1 >> 7) & 1;         // 番号のバイトの最下位に入る
	switch (e.cmd) {
	case 0xc0: send({ 0xf0, 0x43, dev, u8(0x08 | top), a, b, 0xf7 }); break;
	case 0xc1: send({ 0xf0, 0x43, dev, u8(0x00 | top), a, b, 0xf7 }); break;
	case 0xc2: send({ 0xf0, 0x43, dev, u8(0x04 | top), a, b, 0xf7 }); break;
	case 0xc3: send({ 0xf0, 0x43, dev, u8(0x11 | top), a, b, 0xf7 }); break;
	case 0xc5:
		if (a < 0x40) send({ 0xf0, 0x43, dev, 0x15, a, b, 0xf7 });
		else          send({ 0xf0, 0x43, dev, 0x15, a, u8(e.v2 & 0x0f), u8(e.v2 >> 4), 0xf7 });
		break;
	case 0xc6: send({ 0xf0, 0x43, 0x75, m_ch, 0x10, a, b, 0xf7 }); break;
	case 0xc7: send({ 0xf0, 0x43, dev, u8(0x12 | top), a, b, 0xf7 }); break;
	case 0xc8: send({ 0xf0, 0x43, dev, u8(0x13 | top), a, b, 0xf7 }); break;
	case 0xc9: send({ 0xf0, 0x43, dev, u8(0x10 | top), a, b, 0xf7 }); break;
	case 0xca: send({ 0xf0, 0x43, dev, 0x10, 0x7b, a, b, 0xf7 }); break;
	case 0xcb: send({ 0xf0, 0x43, dev, 0x10, 0x7c, a, b, 0xf7 }); break;
	case 0xcc: send({ 0xf0, 0x43, dev, u8(0x1b | top), a, b, 0xf7 }); break;
	case 0xcd: send({ 0xf0, 0x43, dev, u8(0x18 | top), a, b, 0xf7 }); break;
	case 0xce: send({ 0xf0, 0x43, dev, u8(0x19 | top), a, b, 0xf7 }); break;
	case 0xcf:
		if ((a >= 0x10 && a <= 0x17) || (a >= 0x58 && a <= 0x5f))
			send({ 0xf0, 0x43, dev, 0x1a, a, u8(e.v2 >> 7), b, 0xf7 });
		else
			send({ 0xf0, 0x43, dev, 0x1a, a, b, 0xf7 });
		break;
	}
}

std::vector<u8> track_player::user_sysex(int number) const
{
	const u8 *p = m_song.data + m_song.form->user_sysex + size_t(number) * USER_SYSEX_SIZE;
	return std::vector<u8>(p + m_song.form->user_name, p + USER_SYSEX_SIZE);
}

// index の後ろに続く F7 の件の中身をつなぐ
std::vector<u8> track_player::inline_sysex(size_t index) const
{
	const size_t len = m_song.form->item, skip = m_song.form->wide ? 1 : 2;
	std::vector<u8> body;
	for (size_t i = index + 1; i < m_track.count; i++) {
		const u8 *p = m_track.items + i * len;
		if (p[0] != 0xf7)
			break;
		body.insert(body.end(), p + skip, p + len);
	}
	return body;
}

// 中身の印を置き換えて送る。印でない 80 以上は下位 7 ビットにする
void track_player::sysex(const std::vector<u8> &body, const item &e)
{
	if (!m_audible)
		return;
	std::vector<u8> msg{ 0xf0 };
	u32 sum = 0;
	for (u8 c : body) {
		if (c == 0xf7)
			break;
		switch (c) {
		case 0x80: c = e.v1 & 0x7f; break;
		case 0x81: c = e.v2 & 0x7f; break;
		case 0x82: c = m_ch; break;
		case 0x83: sum = 0; continue;
		case 0x84: c = checksum(sum); break;
		default:   c &= 0x7f; break;
		}
		msg.push_back(c);
		sum += c;
	}
	if (msg.size() == 1)
		return;
	msg.push_back(0xf7);
	send(std::move(msg));
}

void track_player::bank_program(u8 msb, u8 lsb, u8 program)
{
	if (msb > 0x7f || lsb > 0x7f || program > 0x7f)
		return;
	send({ u8(0xb0 | m_ch), 0, msb });
	send({ u8(0xb0 | m_ch), 32, lsb });
	send({ u8(0xc0 | m_ch), program });
}

void track_player::command(const item &e, size_t index)
{
	// テンポは曲全体のものなので、出力なし・消音のトラックでも効く
	if (e.cmd == 0xe3 || e.cmd == 0xe7) {
		if (e.v1)
			m_out.tempo.push_back({ tick(), e.cmd == 0xe3, e.v1, u8(e.cmd == 0xe7 ? e.v2 : 0) });
		return;
	}
	if (e.cmd == 0xe6) {
		const int number = e.v1 & 0xff;
		leave_channel();
		return set_output(number <= 0x80 ? number : 0);
	}
	if (!m_audible)
		return;

	const u8 a = e.v1 & 0x7f, b = e.v2 & 0x7f;
	const bool a_ok = e.v1 <= 0x7f, ok = a_ok && e.v2 <= 0x7f;

	if (e.cmd >= 0x90 && e.cmd <= 0x97)
		return sysex(user_sysex(e.cmd - 0x90), e);
	if (e.cmd >= 0xc0 && e.cmd <= 0xcf)
		return yamaha_model(e);

	switch (e.cmd) {
	case 0x98:
		sysex(inline_sysex(index), e);
		break;
	case 0xd0:
		m_yamaha.high = a;
		m_yamaha.mid = b;
		break;
	case 0xd1:
		send({ 0xf0, 0x43, m_yamaha.device, m_yamaha.model, m_yamaha.high, m_yamaha.mid, a, b,
		       checksum(u32(m_yamaha.high) + m_yamaha.mid + a + b), 0xf7 });
		break;
	case 0xd2:
		m_yamaha.device = a;
		m_yamaha.model = b;
		break;
	case 0xd3:
		send({ 0xf0, 0x43, m_yamaha.device, m_yamaha.model, m_yamaha.high, m_yamaha.mid, a, b, 0xf7 });
		break;
	case 0xdc:
		send({ 0xf0, 0x41, 0x32, m_ch, a, b, 0xf7 });
		break;
	case 0xdd:
		m_roland.high = a;
		m_roland.mid = b;
		break;
	case 0xde:
		send({ 0xf0, 0x41, m_roland.device, m_roland.model, 0x12, m_roland.high, m_roland.mid, a, b,
		       checksum(u32(m_roland.high) + m_roland.mid + a + b), 0xf7 });
		break;
	case 0xdf:
		m_roland.device = a;
		m_roland.model = b;
		break;
	case 0xe0:
		bank_program(u8(e.v1 >> 8), u8(e.v1), e.v2);
		break;
	case 0xe1:
		if (a_ok) bank_program(0, e.v2, a);
		break;
	case 0xe2:
		if (a_ok) bank_program(e.v2, 0, a);
		break;
	case 0xea:
		if (a_ok) send({ u8(0xd0 | m_ch), a });
		break;
	case 0xeb:
		if (!ok)
			break;
		send({ u8(0xb0 | m_ch), a, b });
		if (a == 64) m_hold = b;
		if (a == 1)  m_modulation = b;
		break;
	case 0xec:
		if (a_ok) send({ u8(0xc0 | m_ch), a });
		break;
	case 0xed:
		if (ok) send({ u8(0xa0 | m_ch), u8(transposed(a)), b });
		break;
	case 0xee:
		if (!ok)
			break;
		send({ u8(0xe0 | m_ch), a, b });
		m_bend_low = a;
		m_bend_high = b;
		break;
	}
}

// 小節の頭を並べる。FC はそれだけで 1 小節。最初の FE（FF）より後ろは数えない
void track_player::find_bars()
{
	bool fresh = true;                      // この件から新しい小節
	for (size_t i = 0; i < m_track.count; i++) {
		const u8 cmd = at(i).cmd;
		if (fresh || cmd == 0xfc)
			m_bars.push_back(i);
		if (is_end(cmd))
			break;
		fresh = cmd == 0xfc || cmd == 0xfd;
	}
}

// 小節へ進む。FC の小節なら、読む場所はその行き先の頭。行き先が無いか、たどりきれなければ FC の件のままにする
// （読めばすぐ小節の終わりになるので、何も鳴らない）
track_player::place track_player::enter_bar(size_t bar) const
{
	if (bar >= m_bars.size())
		return { m_track.count, bar };
	size_t to = m_bars[bar];
	for (int hops = 0; at(to).cmd == 0xfc; hops++) {
		const item e = at(to);
		const size_t number = m_song.form->wide ? e.delay : (e.delay | e.v1 << 8) & 0x3ff;
		if (hops == MAX_HOPS || number >= m_bars.size()) {
			to = m_bars[bar];
			break;
		}
		to = m_bars[number];
	}
	return { to, bar + 1 };
}

// F4。m_place はもう次の件を指している
void track_player::order_mark(int kind)
{
	switch (kind) {
	case 1:                                 // 1 番かっこ・2 番かっこの始まり
		m_ending = true;
		m_ending_start = m_place;
		m_ending_depth = m_loops.size();
		m_ending_passes = 0;
		break;
	case 2:                                 // かっこ
		if (!m_ending || m_loops.size() != m_ending_depth)
			break;
		if (m_ending_passes == 1) {
			m_ending_exit = m_place;
			m_place = m_ending_start;
			m_ending_passes = 2;
		} else {
			if (m_ending_passes == 2)
				m_place = m_ending_exit;
			m_ending_passes = 1;
		}
		break;
	case 3:                                 // コーダへ
		if (m_can_coda) {
			m_can_coda = false;
			m_place = m_coda;
		}
		break;
	case 4:                                 // D.S.
		if (m_can_ds) {
			m_can_ds = false;
			m_can_coda = true;
			m_coda = m_place;
			m_place = m_segno;
		}
		break;
	case 5:                                 // セーニョ
		m_segno = m_place;
		m_can_ds = true;
		m_can_coda = false;
		break;
	}
}

bool track_player::run(std::string &err)
{
	u32 steps = 0;
	m_place = enter_bar(0);
	while (m_place.item < m_track.count) {
		if (++steps > MAX_STEPS || m_out.full())
			return fail_too_long(err);
		const size_t index = m_place.item++;
		const item e = at(index);
		switch (e.cmd) {
		case 0xfc: case 0xfd: case 0xfe: case 0xff:     // どれも小節の終わり
			m_place = enter_bar(m_place.next_bar);
			break;
		case 0xf9:
			if (m_loops.size() < MAX_LOOPS)
				m_loops.push_back({ m_place, 0 });
			break;
		case 0xf8:
			if (m_loops.empty())
				break;
			if (++m_loops.back().passes < (e.delay ? e.delay : 2u))     // 0（無限）は 2 回
				m_place = m_loops.back().start;
			else
				m_loops.pop_back();
			break;
		case 0xf4:
			order_mark(e.delay);
			break;
		default:
			release_until(tick());
			if (e.cmd < 0x80)
				note(e);
			else
				command(e, index);
			if (e.cmd < 0xf0)
				m_now += e.delay;
			break;
		}
	}
	release_until(std::numeric_limits<s64>::max());
	return true;
}

// ---- 刻みから秒へ

// テンポの区切り。頭（時刻 0）に必ず 1 つ、同じ刻みには 1 つだけ
class tempo_map
{
public:
	tempo_map(const song &s, size_t room) : m_ppq(s.ppq), m_base(s.bpm), m_room(room)
	{
		points.push_back({ 0.0, 0, std::min(m_base, MAX_BPM) });
	}
	// changes は時刻の順。なだらかな変化は last まで。区切りが room 個を超えたら false
	bool build(const std::vector<tempo_change> &changes, s64 last);

	std::vector<smf::tempo_point> points;

private:
	void set(s64 tick, double bpm);
	void approach(s64 tick);
	bool ramp_until(s64 tick);

	int    m_ppq;
	double m_base;                      // もとのテンポ
	size_t m_room;
	double m_goal = 0;                  // 目標のテンポ
	u32    m_speed = 0, m_step = 0;     // 値 2（0 なら変化の途中ではない）と k
	s64    m_beat = 0;                  // 次の区切りは、4 分音符の 1/24 の何倍か
};

void tempo_map::set(s64 tick, double bpm)
{
	const smf::tempo_point last = points.back();
	if (last.tick == u64(tick))
		points.back().bpm = bpm;
	else
		points.push_back({ last.time + double(u64(tick) - last.tick) * 60.0 / (last.bpm * m_ppq), u64(tick), bpm });
}

// 目標へ 1 回近づける。計算は 4 分音符の秒数で行う。差を切り詰めた回は、割合が 1 に届いても終わりにしない
// （そのあとは毎回 MAX_APPROACH ずつ近づくので、必ず終わる）
void tempo_map::approach(s64 tick)
{
	const double rate = std::min(double(m_speed) * ++m_step / 4096.0, 1.0);
	const double goal = 60.0 / m_goal;
	double now = 60.0 / points.back().bpm;
	const double gap = goal - now;
	now += std::clamp(gap, -MAX_APPROACH, MAX_APPROACH) * rate;
	if ((rate >= 1.0 && std::abs(gap) <= MAX_APPROACH) || std::abs(goal - now) <= goal / 5000.0) {
		m_speed = 0;
		set(tick, m_goal);
	} else {
		set(tick, 60.0 / now);
	}
}

bool tempo_map::ramp_until(s64 tick)
{
	for (; m_speed; m_beat++) {
		const s64 at = (m_beat * m_ppq + 23) / 24;
		if (at > tick)
			break;
		approach(at);
		if (points.size() > m_room)
			return false;
	}
	return true;
}

bool tempo_map::build(const std::vector<tempo_change> &changes, s64 last)
{
	for (const tempo_change &c : changes) {
		if (!ramp_until(c.tick))
			return false;
		if (c.base)
			m_base = c.value;
		m_goal = std::min(c.base ? m_base : m_base * c.value / 64.0, MAX_BPM);
		m_speed = c.speed;
		if (m_speed) {
			m_step = 0;
			m_beat = c.tick * 24 / m_ppq + 1;
			approach(c.tick);
		} else {
			set(c.tick, m_goal);
		}
		if (points.size() > m_room)
			return false;
	}
	return ramp_until(last);
}

} // namespace

bool is_rcp(const u8 *data, size_t size)
{
	return find_layout(data, size) != nullptr;
}

bool load_from_memory(const u8 *data, size_t size, std::vector<smf::event> &out, std::string &err,
                      smf::song_meta *meta)
{
	out.clear();
	song s{};
	if (!read_song(data, size, s, err))
		return false;

	performance p;
	for (const track_ref &t : s.tracks)
		if (!track_player(s, t, p).run(err))
			return false;

	// トラックの順に積んであるので、同じ時刻はトラックの番号順・件の順のまま
	const auto earlier = [](const auto &a, const auto &b) { return a.tick < b.tick; };
	std::stable_sort(p.events.begin(), p.events.end(), earlier);
	std::stable_sort(p.tempo.begin(), p.tempo.end(), earlier);
	tempo_map tempo(s, MAX_EVENTS - std::min(MAX_EVENTS, p.events.size()));
	if (!tempo.build(p.tempo, p.events.empty() ? 0 : p.events.back().tick))
		return fail_too_long(err);
	std::vector<smf::tempo_point> &map = tempo.points;
	out.reserve(p.events.size());
	size_t k = 0;
	for (timed &e : p.events) {
		while (k + 1 < map.size() && map[k + 1].tick <= u64(e.tick))
			k++;
		e.ev.time = map[k].time + double(u64(e.tick) - map[k].tick) * 60.0 / (map[k].bpm * s.ppq);
		out.push_back(std::move(e.ev));
	}

	if (meta) {
		*meta = smf::song_meta{};
		const char *title = reinterpret_cast<const char *>(data) + TITLE_AT;
		meta->title.assign(title, TITLE_SIZE);
		while (!meta->title.empty() && (meta->title.back() == ' ' || meta->title.back() == 0))
			meta->title.pop_back();
		meta->ppq = s.ppq;
		meta->tempo = std::move(map);
		if (s.num && s.den && !(s.den & (s.den - 1)))
			meta->sig.push_back({ 0, s.num, s.den });
	}
	return true;
}

} // namespace rcp
