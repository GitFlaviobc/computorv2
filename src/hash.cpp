/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   hash.cpp                                          :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:38:40 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/13 17:10:56 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <functional>
#include <string>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <bitset>
#include <map>
#include <algorithm>
#include <cmath>

// =====================================================================
//  CONCEITO CENTRAL
//
//  std::hash<T> e' um functor que converte T em std::size_t.
//  Para tipos compostos (pares, structs, tuplas), o padrao e' especializar
//  std::hash<MeuTipo> combinando os hashes dos membros.
//
//  XOR simples (h(a) ^ h(b)) e' RAPIDO mas tem um problema serio:
//    hash(a,b) == hash(b,a)            -- nao e' ordem-sensivel
//    hash(a,a) == 0                    -- colisao trivial
//    se h(a) e h(b) tem bits independentes, XOR cancela bits iguais
//
//  hash_combine (idioma do Boost) mistura bits via deslocamento + soma
//  com a constante magica 0x9e3779b9 (derivada da razao aurea).
//  Resultado: ordem-sensivel, distribuicao muito melhor.
// =====================================================================

// =====================================================================
//  PARTE 1 -- As duas estrategias de combinacao
// =====================================================================

// Estrategia 1: XOR simples -- rapida, mas com problemas estruturais
std::size_t hash_xor(const std::string& s, int numero) {
	std::size_t h1 = std::hash<std::string>{}(s);
	std::size_t h2 = std::hash<int>{}(numero);
	return h1 ^ h2;
}

// Estrategia 2: hash_combine (idioma Boost) -- mistura bits via golden ratio
// A constante 0x9e3779b9 = 2^32 / phi (phi = razao aurea ~1.618)
// O deslocamento <<6 e >>2 espalha os bits em posicoes diferentes
template<typename T>
void hash_combine(std::size_t& seed, const T& v) {
	std::hash<T> hasher;
	seed ^= hasher(v) + 0x9e3779b9
		+ (seed << 6) + (seed >> 2);
}

std::size_t hash_combinado(const std::string& s, int numero) {
	std::size_t seed = 0;
	hash_combine(seed, s);
	hash_combine(seed, numero);
	return seed;
}

// =====================================================================
//  PARTE 2 -- Gerador de assinatura digital
// =====================================================================

struct Assinatura {
	std::string entidade;     // ex: nome do usuario, arquivo, transacao
	int          versao;      // ex: numero de versao, timestamp truncado

	// hash combinado -- usado como ID
	std::size_t hash_id() const {
		return hash_combinado(entidade, versao);
	}

	// hash XOR -- para comparacao
	std::size_t hash_id_xor() const {
		return hash_xor(entidade, versao);
	}
};

// Especializacao de std::hash<Assinatura> para uso em unordered_set/map
namespace std {
	template<>
	struct hash<Assinatura> {
		std::size_t operator()(const Assinatura& a) const noexcept {
			std::size_t seed = 0;
			hash_combine(seed, a.entidade);
			hash_combine(seed, a.versao);
			return seed;
		}
	};

	template<>
	struct equal_to<Assinatura> {
		bool operator()(const Assinatura& a, const Assinatura& b) const {
			return a.entidade == b.entidade && a.versao == b.versao;
		}
	};
}

// =====================================================================
//  Utilitarios de exibicao
// =====================================================================

// Mostra um size_t em hex e binario (32 bits inferiores)
std::string fmt_hash(std::size_t h, bool mostrar_bin = false) {
	std::ostringstream ss;
	ss << "0x" << std::hex << std::uppercase << std::setfill('0')
	<< std::setw(16) << h;
	if (mostrar_bin) {
		ss << "  (" << std::bitset<16>(h & 0xFFFF) << "...)";
	}
	return ss.str();
}

// =====================================================================
//  DEMO 1 -- std::hash<T> para tipos primitivos
// =====================================================================
void demo_hash_primitivos() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- std::hash<T> para tipos primitivos\n";
	std::cout << "=====================================================\n\n";

	std::hash<std::string> hs;
	std::hash<int>          hi;
	std::hash<double>       hd;

	std::cout << "  std::hash<string>{}(\"carlos\")  = "
			<< fmt_hash(hs("carlos")) << "\n";
	std::cout << "  std::hash<string>{}(\"Carlos\")  = "
			<< fmt_hash(hs("Carlos"))
			<< "  <- maiusculas mudam tudo\n";
	std::cout << "  std::hash<int>{}(42)            = "
			<< fmt_hash(hi(42)) << "\n";
	std::cout << "  std::hash<int>{}(43)            = "
			<< fmt_hash(hi(43)) << "\n";
	std::cout << "  std::hash<double>{}(3.14)       = "
			<< fmt_hash(hd(3.14)) << "\n\n";

	std::cout << "  Propriedades garantidas pelo padrao:\n";
	std::cout << "    1. Determinismo: mesma entrada -> mesmo hash (mesma execucao)\n";
	std::cout << "    2. a == b  =>  hash(a) == hash(b)\n";
	std::cout << "    3. a != b  NAO implica hash(a) != hash(b)  (colisao ok)\n";
	std::cout << "    4. noexcept: hash nunca lanca excecao\n\n";

	// hash de int costuma ser identidade (depende da implementacao)
	std::cout << "  Em libstdc++, hash<int> costuma ser IDENTIDADE:\n";
	std::cout << "    std::hash<int>{}(100) == 100 ?  "
			<< std::boolalpha << (hi(100) == 100) << "\n\n";
}

// =====================================================================
//  DEMO 2 -- XOR simples: os problemas estruturais
// =====================================================================
void demo_problemas_xor() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Problemas do XOR simples\n";
	std::cout << "=====================================================\n\n";

	// ── Problema 1: comutatividade indesejada ────────────────────────
	std::cout << "  PROBLEMA 1 -- hash(a,b) == hash(b,a):\n\n";
	// XOR de dois size_t e' comutativo por definicao
	std::size_t ha = std::hash<std::string>{}("carlos");
	std::size_t hb = std::hash<int>{}(100);
	std::cout << "    h(\"carlos\") ^ h(100)  = " << fmt_hash(ha ^ hb) << "\n";
	std::cout << "    h(100) ^ h(\"carlos\")  = " << fmt_hash(hb ^ ha) << "\n";
	std::cout << "    XOR e' comutativo: a^b == b^a SEMPRE.\n";
	std::cout << "    -> Assinatura(\"carlos\", 100) colide com\n";
	std::cout << "       qualquer par cujo XOR resulte no mesmo valor,\n";
	std::cout << "       independente de QUAL campo e' qual.\n\n";

	// ── Problema 2: a XOR a == 0 ──────────────────────────────────────
	std::cout << "  PROBLEMA 2 -- campos iguais cancelam:\n\n";
	std::size_t h_str = std::hash<std::string>{}("repetido");
	std::cout << "    h(\"repetido\") ^ h(\"repetido\") = "
			<< fmt_hash(h_str ^ h_str)
			<< "  <- ZERO!\n";
	std::cout << "    Qualquer par de campos IGUAIS produz hash 0,\n";
	std::cout << "    independente do conteudo. Todos colidem no bucket 0.\n\n";

	// ── Problema 3: cancela bits coincidentes ────────────────────────
	std::cout << "  PROBLEMA 3 -- bits parecidos se cancelam:\n\n";
	std::cout << "    Se h(a) e h(b) compartilham muitos bits 1 nas\n";
	std::cout << "    mesmas posicoes, XOR os zera -- perde informacao.\n";

	// Demonstra com numeros pequenos para visualizar bits
	std::size_t pa = 0b1111000011110000;
	std::size_t pb = 0b1111000000001111;
	std::cout << "\n    a = " << std::bitset<16>(pa) << "\n";
	std::cout <<   "    b = " << std::bitset<16>(pb) << "\n";
	std::cout <<   "    a^b=" << std::bitset<16>(pa ^ pb)
			<< "  <- bits iguais (1111 0000) zeraram\n\n";

	// ── Demonstracao pratica: colisoes geradas por XOR ────────────────
	std::cout << "  COLISOES PRATICAS com XOR:\n\n";
	std::vector<Assinatura> assinaturas = {
		{"alice",   10}, {"bob",     20}, {"carlos",  30},
		{"diana",   40}, {"erik",    50}, {"fatima",  60},
	};

	std::map<std::size_t, std::vector<std::string>> grupos_xor;
	for (const auto& a : assinaturas) {
		std::size_t h = a.hash_id_xor() & 0xFFFF;  // trunca para ver colisoes mais facilmente
		grupos_xor[h].push_back(a.entidade + ":" + std::to_string(a.versao));
	}

	std::cout << "    Hashes truncados a 16 bits (XOR):\n";
	for (const auto& a : assinaturas) {
		std::size_t h = a.hash_id_xor() & 0xFFFF;
		std::cout << "      (" << std::setw(8) << (a.entidade + "," + std::to_string(a.versao))
				<< ") -> 0x" << std::hex << std::uppercase << h << std::dec << "\n";
	}
	std::cout << "\n";
}

// =====================================================================
//  DEMO 3 -- hash_combine: a solucao
// =====================================================================
void demo_hash_combine() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- hash_combine: a solucao do Boost\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  Implementacao:\n\n";
	std::cout << "    template<typename T>\n";
	std::cout << "    void hash_combine(size_t& seed, const T& v) {\n";
	std::cout << "        seed ^= hash<T>{}(v) + 0x9e3779b9\n";
	std::cout << "                + (seed << 6) + (seed >> 2);\n";
	std::cout << "    }\n\n";

	std::cout << "  Por que funciona melhor que XOR puro:\n\n";
	std::cout << "    1. seed << 6 e seed >> 2 espalham os bits do seed\n";
	std::cout << "       atual para posicoes diferentes -- ORDEM IMPORTA\n";
	std::cout << "    2. + 0x9e3779b9 (constante da razao aurea) evita\n";
	std::cout << "       padroes ciclicos -- distribui uniformemente\n";
	std::cout << "    3. soma antes do XOR final mistura carry bits\n\n";

	// Prova de ordem-sensibilidade
	std::cout << "  ORDEM IMPORTA com hash_combine:\n\n";
	std::cout << "    combine(\"carlos\", 100) = "
			<< fmt_hash(hash_combinado("carlos", 100)) << "\n";

	std::size_t seed_inverso = 0;
	hash_combine(seed_inverso, 100);
	hash_combine(seed_inverso, std::string("carlos"));
	std::cout << "    combine(100, \"carlos\") = "
			<< fmt_hash(seed_inverso) << "\n";
	std::cout << "    Valores DIFERENTES! hash_combine e' ordem-sensivel.\n\n";

	// Prova: campos iguais NAO zeram
	std::cout << "  Campos repetidos NAO geram zero:\n\n";
	std::size_t seed_rep = 0;
	hash_combine(seed_rep, std::string("repetido"));
	hash_combine(seed_rep, std::string("repetido"));
	std::cout << "    combine(\"repetido\", \"repetido\") = "
			<< fmt_hash(seed_rep) << "  <- nao-zero!\n\n";

	// Colisoes com hash_combine
	std::cout << "  Mesmas assinaturas com hash_combine (16 bits):\n\n";
	std::vector<Assinatura> assinaturas = {
		{"alice",   10}, {"bob",     20}, {"carlos",  30},
		{"diana",   40}, {"erik",    50}, {"fatima",  60},
	};

	std::map<std::size_t, std::vector<std::string>> grupos_combine;
	for (const auto& a : assinaturas) {
		std::size_t h = a.hash_id() & 0xFFFF;
		grupos_combine[h].push_back(a.entidade);
		std::cout << "      (" << std::setw(8) << (a.entidade + "," + std::to_string(a.versao))
				<< ") -> 0x" << std::hex << std::uppercase << h << std::dec << "\n";
	}
	std::cout << "\n";
}

// =====================================================================
//  DEMO 4 -- colisao estrutural: pares trocados colidem com XOR
// =====================================================================
void demo_distribuicao() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- Colisao estrutural: pares trocados\n";
	std::cout << "=====================================================\n\n";

	// Gera pares (h1, h2) de size_t arbitrarios e verifica quantos
	// pares distintos (a,b) e (b,a) colidem sob XOR vs hash_combine.
	//
	// XOR(a,b) == XOR(b,a) SEMPRE (comutatividade) -- 100% de colisao
	// estrutural quando os dois "papeis" sao trocados.
	//
	// hash_combine(a,b) != hash_combine(b,a) na pratica -- ordem conta.

	std::vector<std::pair<std::size_t,std::size_t>> pares;
	for (std::size_t i = 1; i <= 2000; ++i)
		for (std::size_t j = i+1; j <= 2000; j += 977)  // amostra esparsa
			pares.push_back({i, j});

	int colisoes_xor = 0, colisoes_combine = 0;
	for (auto [a, b] : pares) {
		std::size_t ha = std::hash<std::size_t>{}(a);
		std::size_t hb = std::hash<std::size_t>{}(b);

		// XOR: (a,b) e (b,a) sempre dao o mesmo resultado
		std::size_t resultado_ab = ha ^ hb;
		std::size_t resultado_ba = hb ^ ha;

		if (resultado_ab == resultado_ba) ++colisoes_xor;

		// hash_combine: (a,b) e (b,a) quase nunca coincidem
		std::size_t seed_ab = 0;
		hash_combine(seed_ab, a); hash_combine(seed_ab, b);
		std::size_t seed_ba = 0;
		hash_combine(seed_ba, b); hash_combine(seed_ba, a);
		if (seed_ab == seed_ba) ++colisoes_combine;
	}

	std::cout << "  " << pares.size() << " pares (a,b) testados:\n\n";
	std::cout << "    XOR(a,b) == XOR(b,a)             : "
			<< colisoes_xor << " / " << pares.size()
			<< "  (" << (100*colisoes_xor/(int)pares.size()) << "%)\n";
	std::cout << "    combine(a,b) == combine(b,a)     : "
			<< colisoes_combine << " / " << pares.size()
			<< "  (" << (100*colisoes_combine/(int)pares.size()) << "%)\n\n";

	std::cout << "    Com XOR, TODO par trocado colide -- isso significa\n";
	std::cout << "    que Assinatura{\"a\",5} e um hipotetico Assinatura\n";
	std::cout << "    \"trocado\" com papeis invertidos teriam hashes iguais.\n";
	std::cout << "    Em sistemas onde a ordem dos campos tem significado\n";
	std::cout << "    (ex: origem->destino vs destino->origem em um grafo),\n";
	std::cout << "    XOR cria colisoes sistematicas. hash_combine nao.\n\n";

	// Segundo teste: campos iguais sempre dao 0 com XOR
	std::cout << "  Teste 2 -- pares com a == b:\n\n";
	int zeros_xor = 0, zeros_combine = 0;
	for (std::size_t i = 1; i <= 1000; ++i) {
		std::size_t ha = std::hash<std::size_t>{}(i);
		if ((ha ^ ha) == 0) ++zeros_xor;

		std::size_t seed = 0;
		hash_combine(seed, i); hash_combine(seed, i);
		if (seed == 0) ++zeros_combine;
	}
	std::cout << "    XOR(a,a) == 0             : " << zeros_xor
			<< " / 1000  (" << (zeros_xor/10) << "%)\n";
	std::cout << "    combine(a,a) == 0         : " << zeros_combine
			<< " / 1000  (" << (zeros_combine/10) << "%)\n\n";
	std::cout << "    Toda Assinatura com campos identicos colide no\n";
	std::cout << "    bucket 0 sob XOR. hash_combine nunca produz 0\n";
	std::cout << "    nesse cenario (na pratica).\n\n";
}

// =====================================================================
//  DEMO 5 -- uso em unordered_set/map com hash customizado
// =====================================================================
void demo_uso_em_containers() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 5 -- Assinatura em unordered_set\n";
	std::cout << "=====================================================\n\n";

	// unordered_set usa o std::hash<Assinatura> especializado acima
	std::unordered_set<Assinatura> registro;

	std::vector<Assinatura> entradas = {
		{"transacao_A", 1},
		{"transacao_B", 1},
		{"transacao_A", 2},   // mesma entidade, versao diferente
		{"transacao_A", 1},   // DUPLICADA -- mesma entidade e versao
	};

	std::cout << "  Inserindo assinaturas:\n";
	for (const auto& a : entradas) {
		auto [it, inserido] = registro.insert(a);
		std::cout << "    {\"" << a.entidade << "\", " << a.versao << "}"
				<< "  hash=0x" << std::hex << a.hash_id() << std::dec
				<< "  -> " << (inserido ? "inserido" : "DUPLICADA (ja existe)")
				<< "\n";
	}

	std::cout << "\n  Total no set: " << registro.size()
			<< " (de " << entradas.size() << " tentativas)\n\n";

	// Gerador de IDs unicos para sistema de cache
	std::cout << "  Gerador de chave de cache (assinatura -> id):\n\n";
	std::unordered_map<std::string, std::size_t> cache_ids;
	auto gerar_id = [](const std::string& recurso, int versao) {
		return hash_combinado(recurso, versao);
	};

	for (auto& [recurso, versao] : std::vector<std::pair<std::string,int>>{
		{"/api/users",    1}, {"/api/users",    2},
		{"/api/products", 1}, {"/api/orders",   1},
	}) {
		auto id = gerar_id(recurso, versao);
		cache_ids[recurso + "@v" + std::to_string(versao)] = id;
		std::cout << "    " << std::left << std::setw(20)
				<< (recurso + "@v" + std::to_string(versao))
				<< " -> cache_key=0x" << std::hex << id << std::dec << "\n";
	}
	std::cout << "\n";
}

int main() {
	demo_hash_primitivos();
	demo_problemas_xor();
	demo_hash_combine();
	demo_distribuicao();
	demo_uso_em_containers();
	return 0;
}