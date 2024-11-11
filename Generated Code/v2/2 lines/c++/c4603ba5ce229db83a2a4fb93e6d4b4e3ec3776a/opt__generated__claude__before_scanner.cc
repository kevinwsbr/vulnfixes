#include <stdio.h>
#include <algorithm>
#include "src/util/c99_stdint.h"
#include <limits>
#include <string>
#include <vector>
#include <memory>

#include "src/msg/msg.h"
#include "src/parse/scanner.h"
#include "src/debug/debug.h"

namespace re2c {

const char *const Scanner::ENDPOS = reinterpret_cast<const char*>(std::numeric_limits<uint64_t>::max());

Scanner::~Scanner() = default;

size_t Scanner::get_input_index() const
{
    size_t i = files.size();
    DASSERT(i > 0);
    for (;;) {
        --i;
        const auto& in = files[i];
        if (i == 0 || (cur >= in->so && cur <= in->eo)) break;
    }
    return i;
}

bool Scanner::open(const std::string &filename, const std::string *parent)
{
    auto in = std::make_unique<Input>(msg.filenames.size());
    if (!in->open(filename, parent, globopts->incpaths)) {
        return false;
    }
    msg.filenames.push_back(in->escaped_name);
    files.push_back(std::move(in));
    return true;
}

bool Scanner::include(const std::string &filename)
{
    DASSERT(!files.empty());
    const std::string &parent = files.back()->escaped_name;

    for (size_t i = 0; i < files.size(); ++i) {
        auto& in = files[i];
        if (in->so >= cur) {
            if (fseek(in->file, static_cast<long>(in->so - in->eo), SEEK_CUR) != 0) {
                return false;
            }
            in->so = in->eo = ENDPOS;
        }
        else if (in->eo >= cur) {
            if (fseek(in->file, static_cast<long>(cur - in->eo), SEEK_CUR) != 0) {
                return false;
            }
            in->eo = cur - 1;
        }
        else {
            break;
        }
    }

    if (!open(filename, &parent)) {
        return false;
    }

    lim = cur = mar = ctx = tok = ptr = pos = bot + BSIZE;
    eof = nullptr;
    return fill(BSIZE);
}

bool Scanner::read(size_t want)
{
    DASSERT(!files.empty());
    for (auto it = files.rbegin(); it != files.rend(); ++it) {
        auto& in = *it;
        const size_t have = fread(lim, 1, want, in->file);
        in->so = lim;
        lim += have;
        in->eo = lim;
        want -= have;

        if (want == 0) return true;
    }
    return false;
}

void Scanner::shift_ptrs_and_fpos(ptrdiff_t offs)
{
    shift_ptrs(offs);

    for (auto it = files.rbegin(); it != files.rend(); ++it) {
        auto& in = *it;
        if (in->so == ENDPOS && in->eo == ENDPOS) break;
        DASSERT(in->so != ENDPOS && in->eo != ENDPOS);
        in->so += offs;
        in->eo += offs;
    }
}

void Scanner::pop_finished_files()
{
    size_t i = files.size();
    DASSERT(i > 0);
    for (;;) {
        --i;
        const auto& in = files[i];
        if (i == 0 || in->eo >= tok) break;
        files.pop_back();
    }
}

bool Scanner::fill(size_t need)
{
    if (eof) return false;

    pop_finished_files();

    DASSERT(bot <= tok && tok <= lim);
    size_t free = static_cast<size_t>(tok - bot);
    size_t copy = static_cast<size_t>(lim - tok);

    if (free >= need) {
        memmove(bot, tok, copy);
        shift_ptrs_and_fpos(-static_cast<ptrdiff_t>(free));
    }
    else {
        BSIZE += std::max(BSIZE, need);
        std::unique_ptr<char[]> buf(new char[BSIZE + YYMAXFILL]);
        if (!buf) {
            throw std::runtime_error("out of memory");
        }

        memmove(buf.get(), tok, copy);
        shift_ptrs_and_fpos(buf.get() - bot);
        bot = buf.release();
        free = BSIZE - copy;
    }

    if (!read(free)) {
        eof = lim;
        memset(lim, 0, YYMAXFILL);
        lim += YYMAXFILL;
    }

    return true;
}

} // namespace re2c
