# Modern C++17 Standard Library — 16 Hands-On Projects

A collection of 16 self-contained C++17 programs, each built around a single
component of the Standard Library. Every project compiles cleanly with
`-std=c++17 -Wall -Wextra` and includes a runnable demo that prints empirical
evidence (memory addresses, benchmarks, hash distributions, ref-counts) rather
than just describing behavior in comments.

The goal of this repository is twofold: to serve as a structured learning path
through the parts of modern C++ that show up constantly in production code
(containers, type-safe unions, smart pointers, move semantics, hashing), and
to demonstrate, to anyone reviewing this code, a working understanding of
*why* each tool exists, *when* to reach for it, and *what it costs* — not just
its syntax.

## How to build

Each project is a single `.cpp` file with no external dependencies beyond the
standard library.

```bash
g++ -std=c++17 -Wall -Wextra -O2 projNN_name.cpp -o projNN
./projNN
```

## Learning path

The 16 projects are organized into four progressive tracks. Each track builds
on concepts from the previous one — by the end, the projects start combining
multiple STL features into realistic small systems (an event bus, a directory
tree, a UI renderer with a command dispatcher).

---

### Track 1 — Containers and Memory Layout

These four projects establish the foundation: how the STL's core containers
actually store data, when they allocate, and what that means for performance.

#### 01 — `std::vector`: Dynamic Circular Log Buffer
**File:** `proj01_vector.cpp`

A log buffer that demonstrates `std::vector`'s reallocation strategy in
real time. The program prints the internal buffer address (`data()`) after
every `push_back`, showing the classic doubling pattern (1 → 2 → 4 → 8 → 16)
and proving that every reallocation invalidates all previously held pointers
and iterators. A second demo shows how `reserve()` eliminates these
reallocations entirely, and a third wraps the vector in a fixed-capacity
circular buffer that overwrites the oldest entries once full — a pattern
common in logging systems, ring buffers for audio/network data, and
telemetry pipelines.

**Key takeaways:** `size()` vs `capacity()`, amortized O(1) `push_back`,
iterator invalidation, `reserve()` as a performance discipline.

#### 02 — `std::array`: Stack-Allocated 3×3 Matrix Multiplication
**File:** `proj02_array.cpp`

Implements 3×3 matrix multiplication using `std::array<std::array<double,3>,3>`
entirely on the stack, then benchmarks it against an equivalent
`std::vector<std::vector<double>>` implementation on the heap. The benchmark
ran **2 million multiplications** and measured a **4.5× speedup** for the
stack version — driven by zero `malloc`/`free` calls versus 4 heap
allocations per call for the heap version. The project also demonstrates that
`std::array`'s size is part of its *type*, enabling `operator==` and contiguous
flat-pointer access (`m[0].data()`) that C-style arrays lose when passed to
functions.

**Key takeaways:** compile-time-sized containers, cache locality, the real
cost of nested `vector<vector<T>>` for numeric data, when to choose stack
over heap.

#### 03 — `std::pair`: Cartesian Coordinates with Structured Bindings
**File:** `proj03_pair.cpp`

A small computational geometry toolkit (distance, midpoint, translation,
rotation) built on `std::pair<double,double>`, used as the vehicle to
showcase C++17's **structured bindings** (`auto [x, y] = point`). The project
contrasts the pre-C++17 `.first`/`.second` style — opaque and easy to
misread — with the C++17 idiom, and extends into `pair` as a multi-value
return type (`auto [r_min, r_max] = bounding_box_raio(points)`), one of the
most common real-world uses of `pair` in modern codebases.

**Key takeaways:** structured bindings in declarations, range-for loops, and
function returns; `pair` vs. a named `struct` for readability.

#### 04 — `std::unordered_map`: DNS Cache with a Custom Hash Function
**File:** `proj04_umap.cpp`

A hostname → IP cache with TTL expiry, built to expose the internals of
`std::unordered_map` that are normally invisible: `bucket_count()`,
`load_factor()`, `bucket_size()`, and automatic rehashing. The project
implements a custom DJB2 hash for `std::string` and contrasts it against a
deliberately poor hash function (hashing by string length), which causes
"google.com", "amazon.com", and "twitter.com" — all 10 characters — to
collide in the same bucket, degrading lookups from O(1) to O(n). A final
benchmark shows the map outperforming a linear `vector` scan by **~460×** on
10,000 entries.

**Key takeaways:** the contract a custom `std::hash` specialization must
satisfy, `reserve()` to avoid mid-stream rehashes, and the real-world impact
of hash quality on bucket distribution.

---

### Track 2 — Type Safety Without Exceptions or Null

This track covers the C++17 "vocabulary types" — `optional`, `variant`, and
`string_view` — that let APIs express *absence*, *one-of-several-types*, and
*non-owning views* directly in the type system, removing entire categories of
bugs that plagued pre-C++17 code (sentinel values, raw unions, unnecessary
string copies).

#### 05 — `std::optional`: In-Memory Database Lookup
**File:** `proj05_optional.cpp`

A small user database where `buscarPorId()`, `buscarPorEmail()`, etc. all
return `std::optional<Usuario>` instead of throwing, returning a sentinel
`-1`/`nullptr`, or requiring the caller to pre-check existence. The project
walks through four consumption styles — the C++17 `if (auto u = find(...))`
idiom, `has_value()`/`value()`, `value_or()` for defaults, and pointer-style
`operator*`/`operator->` — and measures the actual memory overhead of wrapping
a 232-byte struct in `optional` (8 bytes, for alignment — no heap allocation).
A final demo implements manual `optional` chaining (`transform_opt`), a
preview of the `optional::transform`/`and_then` methods arriving in C++23.

**Key takeaways:** `optional` as a zero-cost alternative to sentinels and raw
pointers; the four idiomatic consumption patterns; nested-optional fields in
structs.

#### 06 — `std::nullopt`: Controlled Absence in Form Validation
**File:** `proj06_nullopt.cpp`

A registration-form validator that distinguishes three states for every
optional field: `std::nullopt` (field was never filled in — and that's fine),
`optional{""}` (field was filled with an empty string — invalid), and
`optional{"value"}` (filled and present). The validator's core logic is a
single rule: *if a field is `nullopt`, skip it silently; if it has a value,
validate it and report a warning if malformed.* The demos run four realistic
form scenarios, including one where all required fields pass but four
optional fields (phone, CPF, website, bio) are present-but-malformed,
producing warnings without failing the form. Closes with `reset()`, `swap()`,
and `emplace()` for managing an `optional`'s lifecycle.

**Key takeaways:** the semantic difference between "absent" and "empty";
designing validation logic that treats `nullopt` as a first-class, valid
state rather than an error.

#### 07 — `std::variant`: Terminal UI Renderer Without Inheritance
**File:** `proj07_variant.cpp`

Three independent structs — `Texto`, `Botao`, `Imagem` — share no base class.
Instead, `using Componente = std::variant<Texto, Botao, Imagem>` lets a single
`std::vector<Componente>` hold all three types contiguously in memory. The
project measures `sizeof` for each type and the variant itself (`120 bytes =
max(48,112,80) + discriminant`), then proves the layout is contiguous by
printing the byte offset of each element in the vector — exactly
`sizeof(Componente)` apart. A login screen and a profile screen are rendered
to the terminal using `std::visit` with a small `VisitorRender` struct,
contrasted against the cost profile of `vector<unique_ptr<Base>>` with virtual
dispatch (vtable pointer, heap allocation per object, pointer-chasing cache
misses).

**Key takeaways:** sum types as a lightweight alternative to inheritance;
contiguous, cache-friendly heterogeneous collections; compiler-enforced
exhaustiveness when visiting a `variant`.

#### 08 — `std::get` / `std::get_if` / `std::holds_alternative`: Network Payload Validator
**File:** `proj08_get_holds.cpp`

A payload validator for `std::variant<int, std::string, std::vector<uint8_t>>`
that processes simulated network packets against a schema. The project lines
up the four extraction APIs side by side — `holds_alternative<T>` (boolean
check only), `get_if<T>` (returns `T*` or `nullptr`, never throws),
`get<T>` (returns `T&` or throws `bad_variant_access`), and `get<N>` (by
index) — and demonstrates `get<int>` actually throwing when the active type is
a `string`. The validator itself relies exclusively on `get_if` to detect
type-confusion attacks (a payload claiming `version` is a string when the
schema expects an `int`), processing five packets — two with deliberately
wrong types — without a single exception. A preview of `std::visit` with
`if constexpr` for serialization sets up project 10.

**Key takeaways:** `get_if` as the safe default for untrusted input; `get` only
once a type has already been verified; the cost of `bad_variant_access`.

#### 14 — `std::string_view`: Zero-Allocation Sentence Tokenizer
**File:** `proj14_stringview.cpp`

A tokenizer (`split`, `split_any`, `trim_view`) that returns
`std::vector<std::string_view>` — every token is a `(pointer, length)` pair
into the *original* string, with zero bytes copied. The project's centerpiece
is a table that prints each token's `data()` pointer as an offset from the
original string's base address and verifies `ptr == base + offset` for all 9
tokens of a sentence. A dedicated lifetime-analysis section reproduces, live,
the three classic `string_view` bugs: a view into a temporary, a view
invalidated by the owning string's reallocation (proven by comparing
`data()` pointers before/after a `+=` that triggers SSO-to-heap promotion),
and a view returned from a function whose local string has gone out of scope.
A benchmark shows passing a string literal to a function taking
`const std::string&` is **~23× slower** than `std::string_view`, due to the
hidden temporary-string allocation. Closes with a zero-allocation CSV parser.

**Key takeaways:** `string_view` as `(ptr, len)`, 16 bytes vs. 32 for
`std::string`; the lifetime rule (*the owner must outlive the view, and must
not be mutated while the view exists*); where to use `string_view` in function
signatures.

---

### Track 3 — Callbacks, Dispatch Patterns, and Ownership

This track covers the mechanisms that let C++ code be both flexible (runtime
polymorphism without inheritance, pluggable behavior) and efficient (shared
ownership without garbage collection, zero-cost move semantics).

#### 09 — `std::function`: Game Event Bus
**File:** `proj09_function.cpp`

An `EventBus` where listeners are `std::function<void(const Evento&)>`,
accepting five distinct callable forms registered for the same event type: a
free function, a captureless lambda, a lambda with captures, a class method
wrapped in a lambda (`SistemaFisica::onColisao`), and a function object
(`operator()` struct). All five are invoked from a single dispatch loop
(`for (auto& s : listeners) s.fn(ev)`), demonstrating type erasure in action.
A full game session wires together physics, audio, and UI systems, including
mid-session listener cancellation by ID. A benchmark measures
`sizeof(std::function<...>) == 32 bytes` and the call overhead versus a direct
lambda call. The final demo uses `std::function` as struct *fields*
(`ao_receber_dano`, `ao_morrer`) to give two enemy types — a goblin and a boss
— completely different behaviors from the same struct, with no inheritance or
`virtual` at all — a Strategy pattern at zero class-hierarchy cost.

**Key takeaways:** type erasure and its cost (SSO vs. heap allocation);
`std::function` as a uniform interface over heterogeneous callables; the
Strategy pattern via function-valued fields.

#### 10 — `std::visit` + `overloaded{}`: Visual Command Dispatcher
**File:** `proj10_visit.cpp`

Builds directly on project 07's `variant<Texto,Botao,Imagem>` and implements
six independent commands — render, measure width, serialize to JSON, generate
accessibility text, apply a dark theme (returning a *transformed* `Componente`),
and type introspection — each as a separate `std::visit` call using the
`overloaded{}` pattern (three lines of template code that turn a set of
lambdas into a single multi-overload visitor via C++17's deduction guides).
The project explains *why* `overloaded{}` works (multiple inheritance +
`using Ts::operator()...`, resolved by ordinary overload resolution at zero
runtime cost) and demonstrates the compiler's exhaustiveness guarantee: if a
new type is added to the `variant` and a lambda is missing from `overloaded{}`,
the code fails to compile. Further demos cover binary `std::visit` (two
variants at once, for pairwise compatibility checks) and chaining multiple
`visit`-based transformations into a pipeline.

**Key takeaways:** `overloaded{}` as the idiomatic C++17 inline visitor;
compile-time exhaustiveness vs. runtime `if/else` chains; visitor-based
transformation pipelines.

#### 11 — `std::shared_ptr` + `std::weak_ptr`: Directory Tree with Cascading Deletion
**File:** `proj11_sharedptr.cpp`

A filesystem-tree simulator where parent directories hold `shared_ptr` to
their children (ownership) and children hold `weak_ptr` back to their parent
(observation only). Every `Nodo` constructor/destructor prints a message with
a live count of instances, so the demos show, byte for byte, what happens to
reference counts as nodes are created, copied, moved, and dropped. The
centerpiece demo builds an 18-node tree and removes a single subtree
(`/home/carlos`), triggering a **cascade of 7 destructions** from one
`vector::erase` call — no manual `delete` anywhere. A dedicated demo
*reproduces a memory leak on purpose*: two nodes holding `shared_ptr` to each
other never reach a reference count of zero, and their destructors are
provably never called. Closes with `make_shared` vs. `shared_ptr(new T)`
(one allocation vs. two) and `weak_ptr::lock()` for safe tree navigation and
search.

**Key takeaways:** the ownership/observation split that prevents reference
cycles; reading `use_count()` correctly; `make_shared` as the default;
`weak_ptr::lock()` as the only safe way to dereference a non-owning reference.

#### 12 — `std::move`: Copy vs. Move Benchmark on 1 Million Strings
**File:** `proj12_move.cpp`

Starts from the ground up: `std::move` is *just a cast* to an rvalue
reference — it moves nothing by itself. The project proves this by moving a
`std::string` and showing `s2.data()` is the *same pointer* `s` had before
(the move constructor stole the heap buffer; zero bytes copied), then does the
same for `std::vector` (three internal pointers swapped). The headline
benchmark assigns one `vector<std::string>` of 1 million ~50-character
strings to another via copy (`dst = src`) vs. move (`dst = std::move(src)`):
copy took **736 ms**, move took **0.1 microseconds** — a **~10.7 million×**
difference, because copy must allocate and copy ~62 MB while move swaps three
pointers regardless of size. Further demos cover NRVO, sink parameters
(`void f(std::vector<T> data)` + internal `std::move`), `emplace_back` vs.
`push_back(std::move(x))`, and `std::swap`'s three-move implementation.

**Key takeaways:** move semantics as pointer-ownership transfer, not data
transfer; when NOT to write `return std::move(x)` (NRVO already handles it);
sink-parameter idiom; `emplace_back` for in-place construction.

---

### Track 4 — Algorithms, Numerics, and Hashing

The final track covers STL algorithms and numeric utilities that turn
explicit loops into declarative pipelines, plus the hashing fundamentals
needed to write correct `std::hash` specializations for custom types.

#### 13 — `std::transform`: String Sanitization Pipeline
**File:** `proj13_transform.cpp`

A configurable pipeline (`trim → collapse whitespace → strip non-ASCII →
uppercase`) applied to a batch of "dirty" strings using a single
`std::transform` call over the whole collection — no explicit loop at the
call site. The project covers both `transform` signatures: unary (`out[i] =
f(in[i])`, including in-place transformation where `dst == src`) and binary
(`out[i] = f(a[i], b[i])`, used to zip two vectors into emails and to diff two
versions of a record field-by-field). A products-and-inventory demo uses
`transform` for *projection* (extracting a `vector<double>` of totals from a
`vector<Produto>`) immediately followed by `std::accumulate` for *reduction* —
the map/reduce pattern in idiomatic STL. Closes with a side-by-side comparison
of the same logic written as an explicit loop vs. `transform`, and guidance on
when each is more appropriate.

**Key takeaways:** unary vs. binary `transform`; in-place transformation;
`transform` + `accumulate` as map/reduce; when a loop is still the better
choice (early exit, stateful accumulation, index-dependent logic).

#### 15 — `std::gcd` / `std::lcm`: Screen Resolution Ratio Simplifier
**File:** `proj15_gcd.cpp`

Uses `std::gcd` (added to `<numeric>` in C++17, and `constexpr`) to reduce
screen resolutions to their simplest aspect ratio — `gcd(1920,1080) = 120` →
`1920/120 : 1080/120` = `16:9`. The `constexpr`-ness is verified with
`static_assert` at compile time, meaning the reduced ratios for known
resolutions exist in the binary as literals with zero runtime division. A
21-resolution table spans mobile, desktop, ultrawide, legacy, and cinema
formats, grouping them by simplified ratio — revealing, for instance, that
`2560×1080` and `5120×2160` (often informally called "21:9") are actually
`64:27`. Further demos use `std::lcm` to compute frame-sync intervals between
common framerates (24/30/60 fps → sync every 120 frames) and verify the
identity `gcd(a,b) * lcm(a,b) == a*b` across several real pairs.

**Key takeaways:** `constexpr` algorithms and `static_assert` as compile-time
tests; `gcd`/`lcm` for ratio simplification, fraction reduction, and frame-rate
synchronization; the `gcd × lcm = a × b` identity.

#### 16 — `std::hash`: Digital Signature Generator (XOR vs. `hash_combine`)
**File:** `proj16_hash.cpp`

Implements and specializes `std::hash<Assinatura>` for a struct combining a
`std::string` and an `int`, comparing two combination strategies head to
head. **XOR (`h1 ^ h2`)** is fast but structurally broken: it's commutative
(`a^b == b^a` always), so `Assinatura{"origem","destino"}` and a
role-swapped pair collide identically — proven across 3,066 generated pairs,
where **100%** collided under XOR and **0%** collided under the alternative.
Equal fields are even worse: `h ^ h == 0` always, so any struct with two equal
fields lands in bucket zero — again 100% under XOR vs. 0% under the
alternative. The fix is the Boost **`hash_combine`** idiom — `seed ^=
hash(v) + 0x9e3779b9 + (seed<<6) + (seed>>2)` — which is order-sensitive
(verified: `combine(a,b) != combine(b,a)`) and never collapses equal inputs to
zero. The specialized `std::hash<Assinatura>` is then used directly as a key
in `std::unordered_set`, correctly detecting a duplicate signature.

**Key takeaways:** the four guarantees a `std::hash` specialization must
satisfy; why naive XOR-combination is a real correctness bug, not just a
"weaker" hash; the `hash_combine` idiom and the golden-ratio constant
`0x9e3779b9`.

---

## Summary table

| # | STL Feature | Project | Core Concept Demonstrated |
|---|---|---|---|
| 01 | `std::vector` | Circular log buffer | Reallocation, `reserve()`, iterator invalidation |
| 02 | `std::array` | 3×3 matrix multiply | Stack allocation, compile-time size, 4.5× speedup |
| 03 | `std::pair` | Cartesian coordinates | Structured bindings, multi-value returns |
| 04 | `std::unordered_map` | DNS cache | Custom hash, buckets, load factor, 460× speedup |
| 05 | `std::optional` | DB lookup | Type-safe absence, `value_or`, optional chaining |
| 06 | `std::nullopt` | Form validator | Three-state fields, controlled absence |
| 07 | `std::variant` | Terminal UI renderer | Sum types, contiguous heterogeneous storage |
| 08 | `get`/`get_if`/`holds_alternative` | Payload validator | Safe vs. throwing extraction |
| 09 | `std::function` | Game event bus | Type erasure, Strategy pattern via fields |
| 10 | `std::visit` + `overloaded{}` | Command dispatcher | Compile-time exhaustive dispatch |
| 11 | `shared_ptr`/`weak_ptr` | Directory tree | Cascading deletion, reference cycles |
| 12 | `std::move` | Copy/move benchmark | 10.7M× speedup, NRVO, sink parameters |
| 13 | `std::transform` | Sanitization pipeline | Map/reduce, unary & binary transform |
| 14 | `std::string_view` | Tokenizer | Zero-allocation views, lifetime analysis |
| 15 | `std::gcd`/`std::lcm` | Resolution ratios | `constexpr`, `static_assert` |
| 16 | `std::hash` | Signature generator | `hash_combine`, collision analysis |

---

## Build all projects

```bash
for f in proj*.cpp; do
    name="${f%.cpp}"
    g++ -std=c++17 -Wall -Wextra -O2 "$f" -o "$name" && echo "OK: $name"
done
```