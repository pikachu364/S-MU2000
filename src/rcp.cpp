// license:BSD-3-Clause
//
// Recomposer の曲ファイルの読み込み。形式の決まりは doc/rcp-format.md。
// smf.o を繋がない道具にも入るので、smf.cpp の関数は呼ばない（型だけ使う）。

#include "compat/cli_text.h"
#include "rcp.h"

#include <algorithm>
#include <cstring>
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
	double bpm;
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
	struct sounding { s64 off; u8 key, status, port; };
	struct loop { size_t start; u32 passes; };

	item at(size_t i) const;
	void send(s64 tick, u8 port, std::vector<u8> bytes);
	void send(std::vector<u8> bytes) { if (m_audible) send(m_now, m_port, std::move(bytes)); }
	void release_until(s64 tick);
	void note(const item &e);
	void command(const item &e, size_t index);
	void yamaha_model(const item &e);
	void set_output(int number);
	void sysex(const std::vector<u8> &body, const item &e);
	std::vector<u8> user_sysex(int number) const;
	std::vector<u8> inline_sysex(size_t index) const;
	bool same_bar(size_t &index, const item &e) const;

	const song &m_song;
	const track_ref &m_track;
	performance &m_out;

	s64  m_now = 0;
	bool m_audible = false;             // 出力なしのトラックなら偽
	u8   m_port = 0, m_ch = 0;
	int  m_transpose = 0;
	address_memory m_roland{ 0x10, 0x16, 0x00, 0x10 };
	address_memory m_yamaha{ 0x10, 0x4c, 0x00, 0x00 };

	std::vector<sounding> m_notes;      // 鳴らした順
	s64  m_next_off = 0;                // m_notes のうち最初に消える時刻
	std::vector<loop> m_loops;
};

track_player::track_player(const song &s, const track_ref &t, performance &out)
	: m_song(s), m_track(t), m_out(out)
{
	const u8 *h = t.head;
	set_output(h[2] & 0x80 ? 0 : h[2] + 1);
	if (!(h[3] & 0x80))
		m_transpose = s.transpose + (h[3] & 0x40 ? h[3] - 0x80 : h[3]);
	m_now = s.wide_offset ? s64(h[4]) : s64(s8(h[4]));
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
	m_audible = number > 0;
	if (!m_audible)
		return;
	m_port = u8((number - 1) / 16);
	m_ch = u8((number - 1) % 16);
}

void track_player::send(s64 tick, u8 port, std::vector<u8> bytes)
{
	m_out.events.push_back({ tick, { 0.0, std::move(bytes), port } });
}

// tick までに消える音を、消える順に消す
void track_player::release_until(s64 tick)
{
	while (!m_notes.empty() && m_next_off <= tick) {
		s64 next = 0;
		size_t kept = 0;
		for (const sounding &n : m_notes) {
			if (n.off == m_next_off) {
				send(n.off, n.port, { n.status, n.key, 0 });
				continue;
			}
			if (!kept || n.off < next)
				next = n.off;
			m_notes[kept++] = n;
		}
		m_notes.resize(kept);
		m_next_off = next;
	}
}

void track_player::note(const item &e)
{
	const int key = e.cmd + m_transpose;
	const u8 velocity = e.v2 & 0x7f;
	if (!m_audible || !e.v1 || !velocity || key < 0 || key > 127)
		return;
	const s64 off = m_now + e.v1;
	const auto held = std::find_if(m_notes.begin(), m_notes.end(), [key](const sounding &n) { return n.key == key; });
	if (held != m_notes.end()) {            // 鳴っている同じ高さの音は、消える時刻だけ替える
		held->off = off;
		m_next_off = std::min_element(m_notes.begin(), m_notes.end(),
		                              [](const sounding &a, const sounding &b) { return a.off < b.off; })->off;
		return;
	}
	send({ u8(0x90 | m_ch), u8(key), velocity });
	m_next_off = m_notes.empty() ? off : std::min(m_next_off, off);
	m_notes.push_back({ off, u8(key), u8(0x80 | m_ch), m_port });
}

// 0〜127 の数を足して 128 で割り切れるようにする（ローランドの検査値）
u8 checksum(u32 sum) { return u8((0x80 - (sum & 0x7f)) & 0x7f); }

// C0〜CF。値は下位 7 ビット
void track_player::yamaha_model(const item &e)
{
	const u8 a = e.v1 & 0x7f, b = e.v2 & 0x7f, dev = u8(0x10 | m_ch);
	const u8 carry = (e.v1 >> 7) & 1;
	switch (e.cmd) {
	case 0xc0: send({ 0xf0, 0x43, dev, u8(0x08 + carry), a, b, 0xf7 }); break;
	case 0xc1: send({ 0xf0, 0x43, dev, u8(0x00 + carry), a, b, 0xf7 }); break;
	case 0xc2: send({ 0xf0, 0x43, dev, u8(0x04 + carry), a, b, 0xf7 }); break;
	case 0xc3: send({ 0xf0, 0x43, dev, 0x11, a, b, 0xf7 }); break;
	case 0xc5: send({ 0xf0, 0x43, dev, 0x15, a, u8(e.v2 & 0x0f), u8(e.v2 >> 4), 0xf7 }); break;
	case 0xc6: send({ 0xf0, 0x43, 0x75, m_ch, 0x10, a, b, 0xf7 }); break;
	case 0xc7: send({ 0xf0, 0x43, dev, 0x12, a, b, 0xf7 }); break;
	case 0xc8: send({ 0xf0, 0x43, dev, 0x13, a, b, 0xf7 }); break;
	case 0xc9: send({ 0xf0, 0x43, dev, 0x10, a, b, 0xf7 }); break;
	case 0xca: send({ 0xf0, 0x43, dev, 0x10, 0x7b, a, b, 0xf7 }); break;
	case 0xcb: send({ 0xf0, 0x43, dev, 0x10, 0x7c, a, b, 0xf7 }); break;
	case 0xcc: send({ 0xf0, 0x43, dev, 0x1b, a, b, 0xf7 }); break;
	case 0xcd: send({ 0xf0, 0x43, dev, 0x18, a, b, 0xf7 }); break;
	case 0xce: send({ 0xf0, 0x43, dev, 0x19, a, b, 0xf7 }); break;
	case 0xcf: send({ 0xf0, 0x43, dev, 0x1a, a, b, 0xf7 }); break;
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

// 中身の印を置き換えて送る。MIDI にならないものは丸ごと送らない
void track_player::sysex(const std::vector<u8> &body, const item &e)
{
	if (!m_audible || e.v1 > 0x7f || e.v2 > 0x7f)
		return;
	std::vector<u8> msg{ 0xf0 };
	u32 sum = 0;
	for (u8 c : body) {
		if (c == 0xf7)
			break;
		switch (c) {
		case 0x80: c = u8(e.v1); break;
		case 0x81: c = e.v2; break;
		case 0x82: c = m_ch; break;
		case 0x83: sum = 0; continue;
		case 0x84: c = checksum(sum); break;
		default:
			if (c > 0x7f)
				return;
		}
		msg.push_back(c);
		sum += c;
	}
	if (msg.size() == 1)
		return;
	msg.push_back(0xf7);
	send(std::move(msg));
}

void track_player::command(const item &e, size_t index)
{
	const u8 a = u8(e.v1), b = e.v2;
	const bool a_ok = e.v1 <= 0x7f, ok = a_ok && b <= 0x7f;

	if (e.cmd >= 0x90 && e.cmd <= 0x97)
		return sysex(user_sysex(e.cmd - 0x90), e);
	if (e.cmd >= 0xc0 && e.cmd <= 0xcf)
		return yamaha_model(e);

	switch (e.cmd) {
	case 0x98:
		sysex(inline_sysex(index), e);
		break;
	case 0xd0:
		if (ok) { m_yamaha.high = a; m_yamaha.mid = b; }
		break;
	case 0xd1:
		if (ok) send({ 0xf0, 0x43, m_yamaha.device, m_yamaha.model, m_yamaha.high, m_yamaha.mid, a, b, 0xf7 });
		break;
	case 0xd2:
		if (ok) { m_yamaha.device = a; m_yamaha.model = b; }
		break;
	case 0xd3:
		if (ok) send({ 0xf0, 0x43, 0x10, 0x4c, m_yamaha.high, m_yamaha.mid, a, b, 0xf7 });
		break;
	case 0xdc:
		if (ok) send({ 0xf0, 0x41, 0x32, m_ch, a, b, 0xf7 });
		break;
	case 0xdd:
		if (ok) { m_roland.high = a; m_roland.mid = b; }
		break;
	case 0xde:
		if (ok) send({ 0xf0, 0x41, m_roland.device, m_roland.model, 0x12, m_roland.high, m_roland.mid, a, b,
		               checksum(u32(m_roland.high) + m_roland.mid + a + b), 0xf7 });
		break;
	case 0xdf:
		if (ok) { m_roland.device = a; m_roland.model = b; }
		break;
	case 0xe1:
	case 0xe2:
		if (ok) {
			send({ u8(0xb0 | m_ch), 0, u8(e.cmd == 0xe2 ? b : 0) });
			send({ u8(0xb0 | m_ch), 32, u8(e.cmd == 0xe1 ? b : 0) });
			send({ u8(0xc0 | m_ch), a });
		}
		break;
	case 0xe6:
		if (e.v1 <= 32)
			set_output(e.v1);
		break;
	case 0xe7:                              // 頭のテンポに対する倍率。40h が 1 倍
		if (e.v1)
			m_out.tempo.push_back({ m_now, m_song.bpm * double(e.v1) / 64.0 });
		break;
	case 0xea:
		if (a_ok) send({ u8(0xd0 | m_ch), a });
		break;
	case 0xeb:
		if (ok) send({ u8(0xb0 | m_ch), a, b });
		break;
	case 0xec:
		if (a_ok) send({ u8(0xc0 | m_ch), a });
		break;
	case 0xed:
		if (ok) {
			int key = a + m_transpose;
			while (key < 0) key += 12;
			while (key > 127) key -= 12;
			send({ u8(0xa0 | m_ch), u8(key), b });
		}
		break;
	case 0xee:
		if (ok) send({ u8(0xe0 | m_ch), a, b });
		break;
	}
}

// FC の行き先。旧形式はトラックの頭からのバイト位置、新形式は 30h から始まる件の番号
bool track_player::same_bar(size_t &index, const item &e) const
{
	const layout &f = *m_song.form;
	const size_t base = f.wide ? 0x30 : f.track_head;
	const size_t to = f.wide ? size_t(e.v1) : (size_t(e.v2) << 8 | e.v1) & ~size_t(3);
	if (to < base)
		return false;
	index = f.wide ? to - base : (to - base) / f.item;
	return index < m_track.count;
}

bool track_player::run(std::string &err)
{
	// 前の小節のくり返し（FC）の間だけ使う
	bool replaying = false, moved = false;
	size_t resume = 0, outer_loops = 0, hops = 0;

	u32 steps = 0;
	for (size_t i = 0; i < m_track.count;) {
		if (++steps > MAX_STEPS || m_out.full())
			return fail(err, CLI_T("The Recomposer file is too long when its repeats are played out",
			                       "Recomposer のファイルのくり返しが多すぎる"));
		const item e = at(i);

		// 小節の終わり。くり返し中なら元の FC の次へ戻り、中で始まったままの F9 は忘れる
		if (replaying && (e.cmd == 0xfd || is_end(e.cmd) || (e.cmd == 0xfc && moved))) {
			replaying = false;
			m_loops.resize(outer_loops);
			i = resume;
			continue;
		}
		if (is_end(e.cmd))
			break;
		if (e.cmd == 0xfc) {
			if (!replaying) {
				replaying = true;
				moved = false;
				resume = i + 1;
				outer_loops = m_loops.size();
				hops = 0;
			}
			if (++hops > m_track.count)
				return fail(err, CLI_T("The bar repeats in the Recomposer file run in a circle",
				                       "Recomposer のファイルの小節のくり返しが輪になっている"));
			if (!same_bar(i, e))
				return fail(err, CLI_T("A bar repeat in the Recomposer file points outside its track",
				                       "Recomposer のファイルの小節のくり返しがトラックの外を指している"));
			continue;
		}
		moved = true;

		if (e.cmd == 0xf9) {
			m_loops.push_back({ i + 1, 0 });
		} else if (e.cmd == 0xf8) {
			// くり返し中の F8 が閉じるのは、その中で始まった F9 だけ
			if (m_loops.size() > (replaying ? outer_loops : 0)) {
				loop &l = m_loops.back();
				if (++l.passes < (e.delay ? e.delay : 2u)) {    // 0（無限）は 2 回
					i = l.start;
					continue;
				}
				m_loops.pop_back();
			}
		} else {
			release_until(m_now);
			if (e.cmd < 0x80)
				note(e);
			else
				command(e, i);
			if (e.cmd < 0xf0)
				m_now += e.delay;
		}
		i++;
	}
	while (!m_notes.empty())
		release_until(m_next_off);
	return true;
}

// ---- 刻みから秒へ

// テンポの区切り。頭（時刻 0）に必ず 1 つ、同じ刻みには 1 つだけ
std::vector<smf::tempo_point> tempo_map(const song &s, std::vector<tempo_change> &changes)
{
	std::stable_sort(changes.begin(), changes.end(),
	                 [](const tempo_change &a, const tempo_change &b) { return a.tick < b.tick; });
	std::vector<smf::tempo_point> map{ { 0.0, 0, double(s.bpm) } };
	for (const tempo_change &c : changes) {
		const smf::tempo_point last = map.back();
		if (last.tick == u64(c.tick))
			map.back().bpm = c.bpm;
		else
			map.push_back({ last.time + double(u64(c.tick) - last.tick) * 60.0 / (last.bpm * s.ppq), u64(c.tick), c.bpm });
	}
	return map;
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
	for (const track_ref &t : s.tracks) {
		if (t.head[5] & 1)                  // 消音のトラックはテンポも使わない
			continue;
		if (!track_player(s, t, p).run(err))
			return false;
	}
	for (timed &e : p.events)               // 負の時刻は 0 に寄せる
		e.tick = std::max<s64>(e.tick, 0);
	for (tempo_change &c : p.tempo)
		c.tick = std::max<s64>(c.tick, 0);

	// トラックの順に積んであるので、同じ時刻はトラックの番号順・件の順のまま
	std::stable_sort(p.events.begin(), p.events.end(),
	                 [](const timed &a, const timed &b) { return a.tick < b.tick; });
	std::vector<smf::tempo_point> map = tempo_map(s, p.tempo);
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
