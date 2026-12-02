// SqlLint — the allowlist check behind `krn_shim_sql_lint` (ENC-1772).
// Design: SqlLint.hpp.

#include "krn/data/SqlLint.hpp"

#include "krn/data/Schema.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <optional>
#include <sstream>
#include <unordered_set>

namespace krn::data {
namespace {

// The server-derived aggregate vocabulary (data/schema/clickhouse_aggregates.txt),
// generated into the build at configure time so the C++ lint and the DDL lint
// (check_no_compute.py) read one list.
constexpr const char* kAggregateNames[] = {
#include "krn/data/generated/ClickHouseAggregates.inc"
};

std::string lower(std::string_view s) {
  std::string out(s);
  for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

const std::unordered_set<std::string>& aggregateSet() {
  static const std::unordered_set<std::string> set = [] {
    std::unordered_set<std::string> s;
    for (const char* n : kAggregateNames) s.insert(lower(n));
    return s;
  }();
  return set;
}

// ClickHouse aggregate-function combinators: `sumIf`, `avgState`,
// `uniqMergeOrNull` are aggregates although the vocabulary lists the base.
bool isAggregate(std::string_view fn) {
  static const std::array<std::string_view, 15> kSuffixes = {
      "if", "array", "map", "state", "simplestate", "merge", "mergestate", "foreach",
      "distinct", "ordefault", "ornull", "resample", "argmin", "argmax", "arrayif"};
  std::string name = lower(fn);
  for (int guard = 0; guard < 8 && !name.empty(); ++guard) {
    if (aggregateSet().count(name) != 0) return true;
    bool stripped = false;
    for (auto suf : kSuffixes) {
      if (name.size() > suf.size() &&
          name.compare(name.size() - suf.size(), suf.size(), suf) == 0) {
        name.resize(name.size() - suf.size());
        stripped = true;
        break;
      }
    }
    if (!stripped) break;
  }
  return false;
}

// Functions that only make sense over a window frame.
bool isWindowFunction(std::string_view fn) {
  static const std::unordered_set<std::string> s = {
      "row_number", "rank", "dense_rank", "percent_rank", "cume_dist", "ntile",
      "laginframe", "leadinframe", "lag", "lead", "first_value", "last_value",
      "nth_value", "exponentialtimedecayedavg", "exponentialtimedecayedsum",
      "exponentialtimedecayedmax", "exponentialtimedecayedcount", "nonnegativederivative"};
  return s.count(lower(fn)) != 0;
}

// Functions that bucket time (or any ordered key) into groups.
bool isTimeBucketing(std::string_view fn) {
  const std::string n = lower(fn);
  static const std::array<std::string_view, 5> kPrefixes = {
      "tostartof", "torelative", "toyyyymm", "tomonday", "timeslot"};
  for (auto p : kPrefixes) {
    if (n.rfind(p, 0) == 0) return true;
  }
  static const std::unordered_set<std::string> s = {
      "intdiv", "intdivorzero", "date_trunc", "datetrunc", "tumble", "tumblestart",
      "tumbleend", "hop", "hopstart", "hopend", "todate", "todate32", "todatetime",
      "todatetime64", "toyear", "toquarter", "tomonth", "todayofmonth", "tohour",
      "tominute", "tosecond", "tounixtimestamp", "toweek", "toisoweek", "modulo",
      "moduloorzero", "round", "floor", "ceil", "roundduration", "rounddown"};
  return s.count(n) != 0;
}

// ---------------------------------------------------------------------------
// Tokens
// ---------------------------------------------------------------------------

enum class Tk { Ident, Int, Number, String, QuotedIdent, Comment, Punct, Bad, End };

struct Token {
  Tk          kind = Tk::End;
  std::string text;   // identifier / punct / integer digits / string contents
};

std::vector<Token> tokenize(std::string_view s) {
  std::vector<Token> out;
  std::size_t i = 0;
  auto isIdStart = [](char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_';
  };
  auto isIdChar = [](char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '$';
  };
  while (i < s.size()) {
    const char c = s[i];
    if (std::isspace(static_cast<unsigned char>(c)) != 0) { ++i; continue; }
    if ((c == '-' && i + 1 < s.size() && s[i + 1] == '-') || c == '#') {
      const auto e = s.find('\n', i);
      out.push_back({Tk::Comment, std::string(s.substr(i, e == s.npos ? s.npos : e - i))});
      i = e == s.npos ? s.size() : e + 1;
      continue;
    }
    if (c == '/' && i + 1 < s.size() && s[i + 1] == '*') {
      const auto e = s.find("*/", i + 2);
      out.push_back({Tk::Comment, std::string(s.substr(i, e == s.npos ? s.npos : e + 2 - i))});
      i = e == s.npos ? s.size() : e + 2;
      continue;
    }
    if (isIdStart(c)) {
      std::size_t j = i + 1;
      while (j < s.size() && isIdChar(s[j])) ++j;
      out.push_back({Tk::Ident, std::string(s.substr(i, j - i))});
      i = j;
      continue;
    }
    if (std::isdigit(static_cast<unsigned char>(c)) != 0) {
      std::size_t j = i;
      while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j])) != 0) ++j;
      bool isInt = true;
      while (j < s.size() && (isIdChar(s[j]) || s[j] == '.')) { isInt = false; ++j; }
      out.push_back({isInt ? Tk::Int : Tk::Number, std::string(s.substr(i, j - i))});
      i = j;
      continue;
    }
    if (c == '\'') {
      std::string v;
      std::size_t j = i + 1;
      bool closed = false;
      while (j < s.size()) {
        if (s[j] == '\\' && j + 1 < s.size()) { v += s[j + 1]; j += 2; continue; }
        if (s[j] == '\'') {
          if (j + 1 < s.size() && s[j + 1] == '\'') { v += '\''; j += 2; continue; }
          closed = true;
          ++j;
          break;
        }
        v += s[j++];
      }
      out.push_back({closed ? Tk::String : Tk::Bad, closed ? v : "unterminated string"});
      i = j;
      continue;
    }
    if (c == '`' || c == '"') {
      const auto e = s.find(c, i + 1);
      out.push_back({Tk::QuotedIdent,
                     std::string(s.substr(i, e == s.npos ? s.npos : e + 1 - i))});
      i = e == s.npos ? s.size() : e + 1;
      continue;
    }
    static const std::array<std::string_view, 7> kTwo = {">=", "<=", "!=", "<>", "||", "::", "->"};
    bool two = false;
    for (auto t : kTwo) {
      if (s.substr(i, 2) == t) {
        out.push_back({Tk::Punct, std::string(t)});
        i += 2;
        two = true;
        break;
      }
    }
    if (two) continue;
    out.push_back({Tk::Punct, std::string(1, c)});
    ++i;
  }
  out.push_back({Tk::End, ""});
  return out;
}

bool kw(const Token& t, std::string_view word) {
  return t.kind == Tk::Ident && lower(t.text) == word;
}
bool punct(const Token& t, std::string_view p) { return t.kind == Tk::Punct && t.text == p; }

// ---------------------------------------------------------------------------
// Naming pass: find every forbidden construct, by clause.
// ---------------------------------------------------------------------------

struct Found {
  std::string construct;
  std::string where;
  bool operator==(const Found&) const = default;
};

std::vector<Found> nameConstructs(const std::vector<Token>& t) {
  std::vector<Found> f;
  auto add = [&](std::string c, std::string w) {
    Found x{std::move(c), std::move(w)};
    if (std::find(f.begin(), f.end(), x) == f.end()) f.push_back(std::move(x));
  };
  std::string clause = "statement";
  int depth = 0;
  for (std::size_t i = 0; i < t.size(); ++i) {
    const Token& k = t[i];
    if (punct(k, "(")) ++depth;
    if (punct(k, ")")) --depth;
    if (k.kind == Tk::Comment) { add("comment", clause); continue; }
    if (k.kind == Tk::QuotedIdent) { add("quoted identifier " + k.text, clause); continue; }
    if (k.kind == Tk::Bad) { add(k.text, clause); continue; }
    if (punct(k, ";")) { add("a statement separator (more than one statement)", clause); continue; }
    if (k.kind == Tk::Ident) {
      const std::string w = lower(k.text);
      // `IN (`, `AND (`, `OVER (` are keywords before a parenthesis, not calls.
      static const std::unordered_set<std::string> kNotCalls = {
          "in", "and", "or", "not", "over", "using", "values", "exists", "as", "on",
          "from", "where", "prewhere", "join", "select", "window", "by", "union", "all"};
      const bool call =
          i + 1 < t.size() && punct(t[i + 1], "(") && kNotCalls.count(w) == 0;
      if (w == "select") {
        if (i > 0 && punct(t[i - 1], "(")) add("subquery", clause);
        else if (i > 0) add("a second SELECT", clause);
        clause = "projection list";
        continue;
      }
      if (depth == 0 && !call) {
        if (w == "from") { clause = "FROM clause"; continue; }
        if (w == "where" || w == "prewhere") {
          if (w == "prewhere") add("PREWHERE", clause);
          clause = "WHERE clause";
          continue;
        }
        if (w == "order") { clause = "ORDER BY clause"; continue; }
        if (w == "settings") { clause = "SETTINGS clause"; continue; }
      }
      if (call) {
        // Window-only first: the server's vocabulary also lists some of them
        // (lagInFrame, exponentialTimeDecayed*) as aggregates.
        if (isWindowFunction(k.text)) add("window function '" + k.text + "'", clause);
        else if (isAggregate(k.text)) add("aggregate function '" + k.text + "'", clause);
        else if (isTimeBucketing(k.text)) add("time bucketing '" + k.text + "'", clause);
        else if (clause == "projection list") add("function '" + k.text + "' (an expression)", clause);
        else if (clause == "WHERE clause" && w != "fromunixtimestamp64nano" && w != "toint64")
          add("function '" + k.text + "'", clause);
        continue;
      }
      if (w == "over" || w == "window") add("window function (" + k.text + ")", clause);
      else if (w == "group") { clause = "GROUP BY clause"; add("GROUP BY", clause); }
      else if (w == "having") { clause = "HAVING clause"; add("HAVING", clause); }
      else if (w == "limit" || w == "offset" || w == "fetch") {
        clause = "LIMIT clause";
        add("LIMIT (" + k.text + ")", clause);
      }
      else if (w == "as") add("computed column (AS)", clause);
      else if (w == "join" || w == "array") add("JOIN (" + k.text + ")", clause);
      else if (w == "union" || w == "intersect" || w == "except") add("set operation (" + k.text + ")", clause);
      else if (w == "with" && i == 0) add("WITH clause", clause);
      else if (w == "distinct") add("DISTINCT", clause);
      else if (w == "final") add("FINAL (merge-time collapsing)", clause);
      else if (w == "sample") add("SAMPLE", clause);
      else if (w == "case" || w == "if") add("conditional expression (" + k.text + ")", clause);
      else if (w == "interval") add("time bucketing (INTERVAL)", clause);
      continue;
    }
    if (clause == "projection list" && k.kind == Tk::Punct && depth == 0) {
      // A call's own parentheses are named with the call, not as operators.
      const bool operand = i > 0 && ((t[i - 1].kind == Tk::Ident && lower(t[i - 1].text) != "select" &&
                                      lower(t[i - 1].text) != "distinct") ||
                                     t[i - 1].kind == Tk::Int ||
                                     t[i - 1].kind == Tk::Number || punct(t[i - 1], ")"));
      if (k.text == "*" && !operand) add("* (not a bare column list)", clause);
      else if (k.text != "," && k.text != "(" && k.text != ")") {
        add("expression operator '" + k.text + "'", clause);
      }
    }
    if (clause == "projection list" && (k.kind == Tk::Int || k.kind == Tk::Number ||
                                        k.kind == Tk::String)) {
      add("constant in the projection (a computed column)", clause);
    }
  }
  return f;
}

// ---------------------------------------------------------------------------
// Allowlist pass: the one permitted shape.
// ---------------------------------------------------------------------------

class Parser {
public:
  Parser(const std::vector<Token>& t, std::string_view database) : t_(t), db_(database) {}

  // nullopt == the statement is exactly the permitted shape.
  std::optional<Found> run() {
    if (!expectKw("select")) return err("SELECT");
    std::vector<std::string> cols;
    clause_ = "projection list";
    do {
      if (cur().kind != Tk::Ident || isKeyword(cur())) return err("a bare column name");
      cols.push_back(cur().text);
      ++i_;
    } while (eatPunct(","));
    clause_ = "FROM clause";
    if (!expectKw("from")) return err("FROM");
    if (cur().kind != Tk::Ident) return err("a database name");
    if (cur().text != db_) {
      return Found{"database '" + cur().text + "' (only '" + std::string(db_) +
                       "' may be read)",
                   "FROM clause"};
    }
    ++i_;
    if (!eatPunct(".")) return err("'.' between database and table");
    if (cur().kind != Tk::Ident) return err("a table name");
    table_ = cur().text;
    ++i_;
    std::unordered_set<std::string> allowed;
    if (table_ == "trades" || table_ == "book_events") {
      const auto schema = schemaFor(table_ == "trades" ? RecordKind::Trade : RecordKind::BookEvent);
      if (schema) {
        for (const auto& fld : schema->fields()) allowed.insert(fld->name());
      }
    } else if (table_ == "ingest_windows") {
      allowed = {"from_ts", "to_ts", "state", "updated_at"};
    } else {
      return Found{"table '" + table_ + "' (not an L1 event table or ingest_windows)",
                   "FROM clause"};
    }
    for (const auto& c : cols) {
      if (allowed.count(c) == 0) {
        return Found{"column '" + c + "' (not a column of " + table_ + ")", "projection list"};
      }
    }
    clause_ = "WHERE clause";
    if (!expectKw("where")) return err("WHERE");
    do {
      if (auto e = predicate()) return e;
    } while (expectKw("and"));
    if (kw(cur(), "order")) {
      clause_ = "ORDER BY clause";
      if (table_ == "ingest_windows") return err("end of statement");
      ++i_;
      if (!expectKw("by")) return err("BY");
      for (std::string_view col : {"symbol", "ts_event", "provider_seq"}) {
        if (col != "symbol" && !eatPunct(",")) return err("','");
        if (cur().kind != Tk::Ident || cur().text != col) {
          return err("ORDER BY symbol, ts_event, provider_seq (the physical sort key)");
        }
        ++i_;
      }
    }
    if (kw(cur(), "settings")) {
      clause_ = "SETTINGS clause";
      ++i_;
      if (cur().kind != Tk::Ident || cur().text != "max_block_size") {
        return err("max_block_size (the only setting a read may carry)");
      }
      ++i_;
      if (!eatPunct("=")) return err("'='");
      if (cur().kind != Tk::Int) return err("an unsigned integer");
      ++i_;
    }
    if (cur().kind != Tk::End) return err("end of statement");
    return std::nullopt;
  }

private:
  const Token& cur() const { return t_[std::min(i_, t_.size() - 1)]; }

  static bool isKeyword(const Token& k) {
    static const std::unordered_set<std::string> s = {
        "select", "from", "where", "and", "or", "not", "as", "distinct", "order", "by",
        "group", "having", "limit", "settings", "over", "join", "union", "with", "in"};
    return s.count(lower(k.text)) != 0;
  }

  bool expectKw(std::string_view w) {
    if (kw(cur(), w)) { ++i_; return true; }
    return false;
  }
  bool eatPunct(std::string_view p) {
    if (punct(cur(), p)) { ++i_; return true; }
    return false;
  }
  bool eatOp() {
    for (std::string_view op : {">=", ">", "<", "<=", "="}) {
      if (eatPunct(op)) return true;
    }
    return false;
  }
  bool eatInt(bool allowNegative) {
    if (allowNegative && punct(cur(), "-") && t_[std::min(i_ + 1, t_.size() - 1)].kind == Tk::Int) {
      i_ += 2;
      return true;
    }
    if (cur().kind == Tk::Int) { ++i_; return true; }
    return false;
  }

  std::optional<Found> predicate() {
    if (cur().kind != Tk::Ident) return err("symbol, ts_event or provider_seq");
    const std::string col = cur().text;
    ++i_;
    if (col == "symbol") {
      if (expectKw("in")) {
        if (!eatPunct("(")) return err("'('");
        do {
          if (cur().kind != Tk::String) return err("a string literal");
          ++i_;
        } while (eatPunct(","));
        if (!eatPunct(")")) return err("')'");
        return std::nullopt;
      }
      if (!eatPunct("=")) return err("IN or '='");
      if (cur().kind != Tk::String) return err("a string literal");
      ++i_;
      return std::nullopt;
    }
    if (table_ == "ingest_windows") {
      if (col != "kind") return err("symbol or kind (ingest_windows' key prefix)");
      if (!eatPunct("=")) return err("'='");
      if (cur().kind != Tk::String) return err("a string literal");
      ++i_;
      return std::nullopt;
    }
    if (col == "ts_event") {
      if (!eatOp()) return err("a comparison");
      if (!(cur().kind == Tk::Ident && cur().text == "fromUnixTimestamp64Nano")) {
        return err("fromUnixTimestamp64Nano(toInt64(<ns>), 'UTC')");
      }
      ++i_;
      if (!eatPunct("(")) return err("'('");
      if (!(cur().kind == Tk::Ident && cur().text == "toInt64")) return err("toInt64");
      ++i_;
      if (!eatPunct("(")) return err("'('");
      if (!eatInt(true)) return err("an integer nanosecond literal");
      if (!eatPunct(")")) return err("')'");
      if (!eatPunct(",")) return err("','");
      if (!(cur().kind == Tk::String && cur().text == "UTC")) return err("'UTC'");
      ++i_;
      if (!eatPunct(")")) return err("')'");
      return std::nullopt;
    }
    if (col == "provider_seq") {
      if (!eatOp()) return err("a comparison");
      if (!eatInt(false)) return err("an unsigned integer");
      return std::nullopt;
    }
    --i_;
    return Found{"predicate on '" + col + "' (only symbol, ts_event and provider_seq may be "
                 "selected on)", clause_};
  }

  std::optional<Found> err(std::string_view expected) const {
    const Token& k = cur();
    const std::string at = k.kind == Tk::End ? "end of statement" : "'" + k.text + "'";
    return Found{"not a permitted selection: expected " + std::string(expected) + " at " + at,
                 clause_};
  }

  const std::vector<Token>& t_;
  std::size_t               i_ = 0;
  std::string_view          db_;
  std::string               table_;
  std::string               clause_ = "statement";
};

}  // namespace

std::vector<LintViolation> SqlLint::check(std::string_view sql, std::string_view database) {
  std::vector<LintViolation> out;
  const auto tokens = tokenize(sql);
  if (tokens.size() == 1) {
    out.push_back({std::string(sql), "an empty statement", "statement"});
    return out;
  }
  for (auto& f : nameConstructs(tokens)) {
    out.push_back({std::string(sql), std::move(f.construct), std::move(f.where)});
  }
  if (out.empty()) {
    Parser p(tokens, database);
    if (auto f = p.run()) {
      out.push_back({std::string(sql), std::move(f->construct), std::move(f->where)});
    }
  }
  return out;
}

std::string SqlLint::describe(const std::vector<LintViolation>& v) {
  std::ostringstream o;
  for (const auto& x : v) {
    o << x.construct << " in " << x.where << ": " << x.statement << "\n";
  }
  return o.str();
}

}  // namespace krn::data
