/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   umap.cpp                                          :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:27:57 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:28:05 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <unordered_map>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <functional>
#include <sstream>
#include <algorithm>
#include <thread>        // std::this_thread::sleep_for (simula TTL)

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 1 — Estrutura de entrada DNS e hash customizada
// ══════════════════════════════════════════════════════════════════════════════

struct EntradaDNS {
	std::string ip;
	int         ttl_segundos;   // time-to-live: quantos segundos a entrada é válida
	std::chrono::steady_clock::time_point inserido_em;

	bool expirou() const {
		auto agora   = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(agora - inserido_em).count();
		return elapsed >= ttl_segundos;
	}
};

// ─── Hash customizada para hostname ──────────────────────────────────────────
// A std::hash<std::string> padrão já é boa, mas aqui implementamos uma
// variante DJB2 para demonstrar como especializar std::hash<T>.
//
// Regras obrigatórias de uma hash válida:
//   1. Se a == b  →  hash(a) == hash(b)   (determinismo)
//   2. hash(a) == hash(b) NÃO implica a == b   (colisão é permitida)
//   3. Distribuição uniforme minimiza colisões e encurta chains
struct HashHostname {
	std::size_t operator()(const std::string& hostname) const noexcept {
		// DJB2: rápida, boa distribuição para strings curtas como hostnames
		std::size_t hash = 5381;
		for (unsigned char c : hostname)
			hash = ((hash << 5) + hash) ^ c;   // hash * 33 XOR c
		return hash;
	}
};

// Hash proposital­mente ruim — coloca tudo no mesmo bucket pelo comprimento
struct HashRuim {
	std::size_t operator()(const std::string& s) const noexcept {
		return s.size();   // "google.com" e "amazon.com" colidem (mesmo tamanho)
	}
};

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 2 — Cache DNS
// ══════════════════════════════════════════════════════════════════════════════

template<typename Hash = HashHostname>
class CacheDNS {
	using Mapa = std::unordered_map<std::string, EntradaDNS, Hash>;
	Mapa mapa_;

public:
	explicit CacheDNS(std::size_t buckets_iniciais = 8) : mapa_(buckets_iniciais) {}

	// Insere ou atualiza uma entrada
	void inserir(const std::string& host, const std::string& ip, int ttl = 60) {
		mapa_[host] = { ip, ttl, std::chrono::steady_clock::now() };
	}

	// Lookup com verificação de TTL — retorna IP ou "" se não encontrado/expirado
	std::string resolver(const std::string& host) {
		auto it = mapa_.find(host);
		if (it == mapa_.end())          return "";   // miss: não está no cache
		if (it->second.expirou()) {
			mapa_.erase(it);            return "";   // miss: TTL expirado
		}
		return it->second.ip;                        // hit
	}

	// Remove entradas expiradas (GC manual)
	int purgar() {
		int removidos = 0;
		for (auto it = mapa_.begin(); it != mapa_.end(); ) {
			if (it->second.expirou()) { it = mapa_.erase(it); ++removidos; }
			else                      { ++it; }
		}
		return removidos;
	}

	// ── Métricas internas do unordered_map ───────────────────────────────────
	void inspecionar(const std::string& titulo) const {
		std::size_t buckets   = mapa_.bucket_count();
		std::size_t tamanho   = mapa_.size();
		float       carga     = mapa_.load_factor();
		float       max_carga = mapa_.max_load_factor();

		std::cout << "\n  ┌─ " << titulo << "\n";
		std::cout << "  │  entries       = " << tamanho   << "\n";
		std::cout << "  │  bucket_count  = " << buckets   << "\n";
		std::cout << "  │  load_factor   = " << std::fixed << std::setprecision(3) << carga
				<< "  (max=" << max_carga << ")\n";

		// Distribuição por bucket — mostra chains e colisões
		std::size_t nao_vazios  = 0;
		std::size_t maior_chain = 0;
		for (std::size_t i = 0; i < buckets; ++i) {
			std::size_t n = mapa_.bucket_size(i);
			if (n > 0) ++nao_vazios;
			maior_chain = std::max(maior_chain, n);
		}
		float ocupacao = buckets ? 100.f * nao_vazios / buckets : 0;

		std::cout << "  │  buckets usados= " << nao_vazios
				<< " / " << buckets
				<< "  (" << std::setprecision(1) << ocupacao << "%)\n";
		std::cout << "  │  maior chain   = " << maior_chain
				<< (maior_chain > 3 ? "  ← degradação! O(n) neste bucket" : "  ✓ ok")
				<< "\n";
		std::cout << "  └────────────────────────────────────────────\n";
	}

	// Imprime em qual bucket cada entrada está
	void mapa_buckets() const {
		std::size_t b = mapa_.bucket_count();
		std::cout << "\n  Distribuição nos buckets (total=" << b << "):\n";
		for (std::size_t i = 0; i < b; ++i) {
			if (mapa_.bucket_size(i) == 0) continue;
			std::cout << "  [bucket " << std::setw(3) << i << "]";
			for (auto it = mapa_.cbegin(i); it != mapa_.cend(i); ++it)
				std::cout << "  \"" << it->first << "\" → " << it->second.ip;
			std::cout << "\n";
		}
	}

	const Mapa& raw() const { return mapa_; }
};

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 1 — Uso básico do cache e anatomia dos buckets
// ══════════════════════════════════════════════════════════════════════════════
void demo_basico() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 1 — Cache DNS: inserção, lookup, TTL e buckets\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	CacheDNS cache(4);   // começa com apenas 4 buckets — forçará rehash

	cache.inspecionar("vazio, 4 buckets iniciais");

	// Inserções progressivas — observe o rehash automático
	std::vector<std::pair<std::string,std::string>> entradas = {
		{"google.com",    "142.250.79.46"},
		{"github.com",    "140.82.121.4" },
		{"amazon.com",    "205.251.242.103"},
		{"cloudflare.com","104.16.132.229"},
		{"meta.com",      "157.240.221.35"},
	};

	for (auto& [host, ip] : entradas) {
		cache.inserir(host, ip, 300);
		std::cout << "  + inserido: " << std::left << std::setw(20) << host
				<< " → " << ip
				<< "  (buckets=" << cache.raw().bucket_count() << ")\n";
	}

	cache.inspecionar("após 5 inserções");
	cache.mapa_buckets();

	// Lookups
	std::cout << "\n  Lookups:\n";
	for (auto& host : {"google.com", "github.com", "inexistente.com"}) {
		std::string ip = cache.resolver(host);
		std::cout << "    " << std::left << std::setw(20) << host
				<< (ip.empty() ? "MISS" : "HIT  → " + ip) << "\n";
	}
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 2 — Rehash e controle do fator de carga
// ══════════════════════════════════════════════════════════════════════════════
void demo_rehash() {
	std::cout << "\n══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 2 — Rehash automático e max_load_factor\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	// Carga padrão = 1.0: rehash quando entries == buckets
	std::unordered_map<std::string, int, HashHostname> m;
	std::cout << "\n  Crescimento automático (max_load_factor=1.0):\n";
	std::cout << "  " << std::setw(5) << "n"
			<< std::setw(10) << "buckets"
			<< std::setw(14) << "load_factor\n";
	std::cout << "  " << std::string(29, '-') << "\n";

	std::size_t buckets_antes = 0;
	for (int i = 0; i < 20; ++i) {
		m["host" + std::to_string(i)] = i;
		if (m.bucket_count() != buckets_antes) {
			std::cout << "  " << std::setw(5) << m.size()
					<< std::setw(10) << m.bucket_count()
					<< std::setw(13) << std::fixed << std::setprecision(3)
					<< m.load_factor();
			if (buckets_antes > 0) std::cout << "  ← REHASH";
			std::cout << "\n";
			buckets_antes = m.bucket_count();
		}
	}

	// reserve() pré-aloca para N entradas evitando rehashes intermediários
	std::cout << "\n  Com reserve(100) antes de inserir:\n";
	std::unordered_map<std::string, int, HashHostname> m2;
	m2.reserve(100);
	std::cout << "  bucket_count após reserve(100) = " << m2.bucket_count() << "\n";
	for (int i = 0; i < 100; ++i) m2["srv" + std::to_string(i)] = i;
	std::cout << "  bucket_count após 100 inserções = " << m2.bucket_count()
			<< "  (sem rehash!)\n";
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 3 — Hash boa vs hash ruim: impacto nas colisões
// ══════════════════════════════════════════════════════════════════════════════
void demo_hash_ruim() {
	std::cout << "\n══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 3 — Hash boa (DJB2) vs hash ruim (por tamanho)\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	CacheDNS<HashHostname> boa(16);
	CacheDNS<HashRuim>     ruim(16);

	std::vector<std::pair<std::string,std::string>> hosts = {
		{"google.com",    "1.1.1.1"}, {"amazon.com",   "2.2.2.2"},
		{"twitter.com",   "3.3.3.3"}, {"youtube.com",  "4.4.4.4"},
		{"netflix.com",   "5.5.5.5"}, {"spotify.com",  "6.6.6.6"},
		{"discord.com",   "7.7.7.7"}, {"dropbox.com",  "8.8.8.8"},
		{"g.com",         "9.9.9.9"}, {"a.io",         "10.0.0.1"},
	};

	for (auto& [h, ip] : hosts) {
		boa.inserir(h, ip);
		ruim.inserir(h, ip);
	}

	boa.inspecionar("Hash DJB2 (boa)");
	ruim.inspecionar("Hash por tamanho (ruim)");

	std::cout << "\n  Hash ruim: \"google.com\", \"amazon.com\", \"twitter.com\"...\n"
			<< "  todos têm 10 chars → hash = 10 → todos no mesmo bucket!\n"
			<< "  Lookup vira O(n) no pior caso.\n";

	std::cout << "\n  Hash boa: valores DJB2 para os mesmos hosts:\n";
	HashHostname h;
	for (auto& [host, _] : hosts)
		std::cout << "    hash(\"" << std::left << std::setw(14) << host + "\") = "
				<< h(host) << "\n";
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 4 — Benchmark: unordered_map vs busca linear em vector
// ══════════════════════════════════════════════════════════════════════════════
void demo_benchmark() {
	std::cout << "\n══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 4 — Benchmark: O(1) hash vs O(n) busca linear\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	const int N = 10'000;
	std::vector<std::pair<std::string,std::string>> dados;
	dados.reserve(N);
	for (int i = 0; i < N; ++i)
		dados.push_back({"host" + std::to_string(i) + ".internal", std::to_string(i)});

	// Popula estruturas
	std::unordered_map<std::string, std::string, HashHostname> umap;
	umap.reserve(N);
	for (auto& [k, v] : dados) umap[k] = v;

	std::string alvo = dados[N - 1].first;   // pior caso: último elemento

	// Benchmark unordered_map
	volatile int sink = 0;
	auto t0 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < 100'000; ++i)
		sink += umap.count(alvo);
	auto t1 = std::chrono::high_resolution_clock::now();
	double t_hash = std::chrono::duration<double, std::micro>(t1 - t0).count();

	// Benchmark vector linear
	auto t2 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < 100'000; ++i)
		for (auto& [k, v] : dados)
			if (k == alvo) { sink++; break; }
	auto t3 = std::chrono::high_resolution_clock::now();
	double t_linear = std::chrono::duration<double, std::micro>(t3 - t2).count();

	std::cout << std::fixed << std::setprecision(0);
	std::cout << "\n  100k lookups no último de " << N << " entries (pior caso):\n\n";
	std::cout << "  unordered_map O(1) : " << std::setw(10) << t_hash   << " µs\n";
	std::cout << "  vector linear O(n) : " << std::setw(10) << t_linear << " µs\n";
	std::cout << "  Speedup            : " << std::setw(10)
			<< std::setprecision(1) << t_linear / t_hash << "×\n\n";
}

int main() {
	demo_basico();
	demo_rehash();
	demo_hash_ruim();
	demo_benchmark();
	return 0;
}