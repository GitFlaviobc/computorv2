/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   gcd.cpp                                           :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:33:56 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:34:03 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <numeric>      // std::gcd, std::lcm (C++17)
#include <array>
#include <string>
#include <iomanip>
#include <cmath>
#include <vector>
#include <algorithm>
#include <sstream>
#include <map>

// =====================================================================
//  CONCEITO CENTRAL
//
//  std::gcd(a, b) -- Greater Common Divisor -- em <numeric> desde C++17.
//  E' constexpr: avaliado em TEMPO DE COMPILACAO para valores literais.
//
//  Para resolucoes: gcd(1920, 1080) = 120
//    1920 / 120 = 16
//    1080 / 120 = 9
//    Proporcao: 16:9
//
//  std::lcm(a, b) -- Least Common Multiple -- vem junto no mesmo header.
//  Relacao: gcd(a,b) * lcm(a,b) == a * b
// =====================================================================

// =====================================================================
//  PARTE 1 -- Tipos e calculos de proporcao
// =====================================================================

struct Proporcao {
	int num;   // numerador   (ex: 16)
	int den;   // denominador (ex: 9)

	constexpr Proporcao(int n, int d) : num(n), den(d) {}

	// Reduz para forma minima usando gcd -- constexpr em C++17
	static constexpr Proporcao reduzir(int w, int h) {
		int g = std::gcd(w, h);
		return {w / g, h / g};
	}

	// Compara duas proporcoes
	constexpr bool operator==(const Proporcao& o) const {
		return num == o.num && den == o.den;
	}

	// Diferenca percentual entre dois floats de proporcao
	double como_float()     const { return static_cast<double>(num) / den; }
};

struct Resolucao {
	int         w, h;
	std::string nome;        // ex: "Full HD", "4K UHD"
	std::string uso;         // ex: "desktop", "mobile", "cinema"
};

// =====================================================================
//  PARTE 2 -- constexpr em acao: calculos em compile time
// =====================================================================

// Demonstra que gcd e' constexpr: valor computado pelo compilador
// static_assert verifica em compile time -- zero custo de runtime
static_assert(std::gcd(1920, 1080) == 120, "gcd(1920,1080) deve ser 120");
static_assert(std::gcd(3840, 2160) == 240,  "gcd(3840,2160) deve ser 240");
static_assert(std::gcd(1280,  720) == 80,   "gcd(1280,720) deve ser 80");
static_assert(std::gcd(  12,    8) == 4,    "gcd(12,8) deve ser 4");

// Proporcoes conhecidas verificadas em compile time
constexpr auto prop_fullhd  = Proporcao::reduzir(1920, 1080);  // 16:9
constexpr auto prop_4k      = Proporcao::reduzir(3840, 2160);  // 16:9
constexpr auto prop_svga    = Proporcao::reduzir( 800,  600);  // 4:3
constexpr auto prop_cinema  = Proporcao::reduzir(2048, 858);   // 2048:858 -> simplificado

static_assert(prop_fullhd.num == 16 && prop_fullhd.den == 9,  "Full HD deve ser 16:9");
static_assert(prop_4k.num     == 16 && prop_4k.den     == 9,  "4K deve ser 16:9");
static_assert(prop_svga.num   ==  4 && prop_svga.den   == 3,  "SVGA deve ser 4:3");

// =====================================================================
//  PARTE 3 -- Formatacao e utilidades
// =====================================================================

std::string fmt_proporcao(int w, int h) {
	int g = std::gcd(w, h);
	return std::to_string(w / g) + ":" + std::to_string(h / g);
}

std::string fmt_mp(int w, int h) {
	double mp = static_cast<double>(w) * h / 1'000'000.0;
	std::ostringstream ss;
	ss << std::fixed << std::setprecision(1) << mp << " MP";
	return ss.str();
}

// Calcula diagonal em polegadas dado DPI
double diagonal_px(int w, int h) {
	return std::sqrt(static_cast<double>(w)*w + static_cast<double>(h)*h);
}

// Detecta nome da proporcao a partir dos valores reduzidos
std::string nome_proporcao(int w, int h) {
	int g = std::gcd(w, h);
	int n = w / g, d = h / g;
	if (n == 16 && d ==  9) return "16:9  (Widescreen)";
	if (n ==  4 && d ==  3) return "4:3   (Padrao)";
	if (n == 16 && d == 10) return "16:10 (WSXGA)";
	if (n == 21 && d ==  9) return "21:9  (Ultrawide)";
	if (n == 32 && d ==  9) return "32:9  (Super Ultrawide)";
	if (n ==  3 && d ==  2) return "3:2   (Surface)";
	if (n ==  5 && d ==  4) return "5:4   (SXGA)";
	if (n ==  1 && d ==  1) return "1:1   (Quadrado)";
	if (n == 18 && d ==  9) return "18:9  (2:1 Fullscreen)";
	if (n == 19 && d ==  9) return "19:9  (Notch)";
	return std::to_string(n) + ":" + std::to_string(d);
}

// =====================================================================
//  DEMO 1 -- gcd passo a passo: algoritmo de Euclides
// =====================================================================
void demo_algoritmo() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- std::gcd: algoritmo de Euclides\n";
	std::cout << "=====================================================\n\n";

	// Mostra o algoritmo manualmente para 1920x1080
	std::cout << "  Algoritmo de Euclides para gcd(1920, 1080):\n\n";
	int a = 1920, b = 1080, passo = 1;
	std::cout << "    " << std::left
			<< std::setw(6) << "passo"
			<< std::setw(8) << "a"
			<< std::setw(8) << "b"
			<< "a % b\n";
	std::cout << "    " << std::string(28, '-') << "\n";
	while (b != 0) {
		int r = a % b;
		std::cout << "    " << std::setw(6) << passo++
				<< std::setw(8) << a
				<< std::setw(8) << b
				<< r << "\n";
		a = b; b = r;
	}
	std::cout << "    GCD = " << a << "\n\n";
	std::cout << "  std::gcd(1920, 1080) = "
			<< std::gcd(1920, 1080) << "  (C++17, constexpr)\n\n";

	// Propriedades de gcd
	std::cout << "  Propriedades:\n";
	std::cout << "    gcd(a, 0)  = a          : gcd(1920, 0)  = "
			<< std::gcd(1920, 0) << "\n";
	std::cout << "    gcd(0, b)  = b          : gcd(0, 1080)  = "
			<< std::gcd(0, 1080) << "\n";
	std::cout << "    gcd(a, a)  = a          : gcd(360, 360) = "
			<< std::gcd(360, 360) << "\n";
	std::cout << "    gcd(a, 1)  = 1          : gcd(1920, 1)  = "
			<< std::gcd(1920, 1) << "\n";
	std::cout << "    gcd * lcm  = a * b      : "
			<< std::gcd(1920, 1080) << " * " << std::lcm(1920, 1080)
			<< " = " << (long long)std::gcd(1920, 1080) * std::lcm(1920, 1080)
			<< " == 1920 * 1080 = " << 1920 * 1080 << "\n\n";

	// constexpr: verificado em compile time
	std::cout << "  constexpr (avaliado em compile time):\n";
	constexpr int g1 = std::gcd(1920, 1080);
	constexpr int g2 = std::gcd(3840, 2160);
	constexpr int g3 = std::gcd( 800,  600);
	std::cout << "    constexpr int g1 = std::gcd(1920, 1080) = " << g1 << "\n";
	std::cout << "    constexpr int g2 = std::gcd(3840, 2160) = " << g2 << "\n";
	std::cout << "    constexpr int g3 = std::gcd( 800,  600) = " << g3 << "\n";
	std::cout << "    -> esses valores estao no binario como literais,\n";
	std::cout << "       sem nenhuma instrucao de divisao em runtime.\n\n";
}

// =====================================================================
//  DEMO 2 -- tabela de resolucoes comuns
// =====================================================================
void demo_tabela_resolucoes() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Tabela de resolucoes e proporcoes\n";
	std::cout << "=====================================================\n\n";

	const std::vector<Resolucao> res = {
		// Mobile
		{ 720,  1280, "HD 720p",          "mobile"  },
		{1080,  1920, "Full HD (retrato)", "mobile"  },
		{1080,  2400, "FHD+ Notch",        "mobile"  },
		{1440,  3200, "QHD+",             "mobile"  },
		// Desktop / Laptop
		{1280,   720, "HD 720p",           "desktop" },
		{1366,   768, "HD+",              "laptop"  },
		{1600,   900, "HD+",              "laptop"  },
		{1920,  1080, "Full HD (1080p)",   "desktop" },
		{2560,  1080, "UW-FHD",           "ultrawide"},
		{2560,  1440, "QHD / 2K",         "desktop" },
		{3440,  1440, "UW-QHD",           "ultrawide"},
		{3840,  2160, "4K UHD",           "desktop" },
		{5120,  2160, "5K2K",             "ultrawide"},
		{7680,  4320, "8K UHD",           "desktop" },
		// Especiais
		{ 800,   600, "SVGA",             "legacy"  },
		{1024,   768, "XGA",              "legacy"  },
		{1280,  1024, "SXGA",             "legacy"  },
		{2560,  1600, "WQXGA",            "laptop"  },
		{2048,  1152, "QWXGA",            "desktop" },
		// Cinema
		{1998,  1080, "2K DCI",           "cinema"  },
		{4096,  2160, "4K DCI",           "cinema"  },
	};

	// Cabecalho
	std::cout << "  " << std::left
			<< std::setw(22) << "Resolucao"
			<< std::setw(10) << "GCD"
			<< std::setw(12) << "Proporcao"
			<< std::setw(10) << "Pixels"
			<< std::setw(12) << "Uso"
			<< "Proporcao nome\n";
	std::cout << "  " << std::string(80, '-') << "\n";

	for (const auto& r : res) {
		int g = std::gcd(r.w, r.h);
		std::cout << "  "
				<< std::setw(7)  << r.w << "x"
				<< std::left << std::setw(13) << r.h
				<< std::setw(10) << g
				<< std::setw(12) << fmt_proporcao(r.w, r.h)
				<< std::setw(10) << fmt_mp(r.w, r.h)
				<< std::setw(12) << r.uso
				<< nome_proporcao(r.w, r.h) << "\n";
	}
	std::cout << "\n";
}

// =====================================================================
//  DEMO 3 -- agrupamento por proporcao
// =====================================================================
void demo_agrupamento() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- Agrupamento por proporcao\n";
	std::cout << "=====================================================\n\n";

	struct Entry { int w, h; };
	std::vector<Entry> resolucoes = {
		{1280,720},{1920,1080},{2560,1440},{3840,2160},{7680,4320},  // 16:9
		{800,600},{1024,768},{1400,1050},{1600,1200},                 // 4:3
		{1280,800},{1440,900},{1680,1050},{1920,1200},{2560,1600},    // 16:10
		{2560,1080},{3440,1440},{5120,2160},                          // 21:9
		{1280,1024},                                                  // 5:4
	};

	// Agrupa por proporcao reduzida
	std::map<std::pair<int,int>, std::vector<Entry>> grupos;
	for (const auto& r : resolucoes) {
		int g = std::gcd(r.w, r.h);
		grupos[{r.w/g, r.h/g}].push_back(r);
	}

	for (const auto& [prop, entries] : grupos) {
		std::cout << "  " << prop.first << ":" << prop.second
				<< "  -- " << nome_proporcao(
					entries[0].w, entries[0].h) << "\n";
		for (const auto& e : entries) {
			double diag = diagonal_px(e.w, e.h);
			std::cout << "    " << std::setw(5) << e.w << " x "
					<< std::setw(5) << e.h
					<< "  gcd=" << std::setw(5) << std::gcd(e.w, e.h)
					<< "  diag=" << std::setw(8) << std::fixed
					<< std::setprecision(0) << diag << " px"
					<< "  " << fmt_mp(e.w, e.h) << "\n";
		}
		std::cout << "\n";
	}
}

// =====================================================================
//  DEMO 4 -- aplicacoes de gcd e lcm alem de resolucoes
// =====================================================================
void demo_aplicacoes() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- gcd e lcm: aplicacoes praticas\n";
	std::cout << "=====================================================\n\n";

	// ── Escala de UI: fator de zoom ──────────────────────────────────
	std::cout << "  [1] Calculo de fator de escala entre resolucoes:\n\n";
	struct Par { int w1,h1,w2,h2; std::string desc; };
	for (auto& p : std::vector<Par>{
		{1920,1080, 3840,2160, "FHD -> 4K"},
		{1280, 720, 1920,1080, "HD  -> FHD"},
		{1920,1080,  960, 540, "FHD -> qFHD (downscale)"},
	}) {
		int gw = std::gcd(p.w2, p.w1);
		int gh = std::gcd(p.h2, p.h1);
		std::cout << "    " << std::left << std::setw(22) << p.desc
				<< p.w1 << "x" << p.h1 << " -> " << p.w2 << "x" << p.h2
				<< "  escala X=" << (p.w2/gw) << "/" << (p.w1/gw)
				<< "  Y=" << (p.h2/gh) << "/" << (p.h1/gh) << "\n";
	}
	std::cout << "\n";

	// ── LCM para sincronizacao de framerates ─────────────────────────
	std::cout << "  [2] lcm para sincronizar framerates:\n\n";
	for (auto [a, b] : std::vector<std::pair<int,int>>{
		{24, 30}, {24, 60}, {30, 60}, {25, 30}, {48, 60}
	}) {
		int l = std::lcm(a, b);
		int g = std::gcd(a, b);
		std::cout << "    fps " << std::setw(2) << a << " e " << std::setw(2) << b
				<< "  ->  gcd=" << std::setw(3) << g
				<< "  lcm=" << std::setw(4) << l
				<< "  sync a cada " << l << " frames\n";
	}
	std::cout << "\n";

	// ── Simplificacao de fracoes ──────────────────────────────────────
	std::cout << "  [3] Simplificacao de fracoes (progressao de zoom):\n\n";
	std::vector<std::pair<int,int>> fracoes = {
		{2,4},{3,6},{4,8},{6,9},{8,12},{15,20},{7,13}
	};
	for (auto [n, d] : fracoes) {
		int g = std::gcd(n, d);
		std::cout << "    " << std::setw(3) << n << "/" << std::setw(3) << d
				<< "  gcd=" << g
				<< "  -> " << (n/g) << "/" << (d/g) << "\n";
	}
	std::cout << "\n";

	// ── DPI e pixels fisicos ─────────────────────────────────────────
	std::cout << "  [4] DPI: quantos pixels por polegada para resolucoes comuns:\n\n";
	struct TelaDPI { int w, h; double polegadas; std::string nome; };
	for (auto& t : std::vector<TelaDPI>{
		{1920,1080, 24.0, "Monitor 24\""},
		{2560,1440, 27.0, "Monitor 27\""},
		{3840,2160, 27.0, "Monitor 4K 27\""},
		{2560,1600, 13.3, "MacBook Pro 13\""},
		{1080,1920,  6.1, "iPhone FHD"},
	}) {
		double diag_px  = diagonal_px(t.w, t.h);
		double dpi      = diag_px / t.polegadas;
		std::string prop = fmt_proporcao(t.w, t.h);
		std::cout << "    " << std::left << std::setw(20) << t.nome
				<< std::setw(12) << (std::to_string(t.w)+"x"+std::to_string(t.h))
				<< std::setw(8)  << prop
				<< std::fixed << std::setprecision(0)
				<< std::setw(6) << dpi << " PPI\n";
	}
	std::cout << "\n";
}

// =====================================================================
//  DEMO 5 -- gcd de N numeros e curiosidades matematicas
// =====================================================================
void demo_matematica() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 5 -- gcd de N numeros e lcm acumulado\n";
	std::cout << "=====================================================\n\n";

	// gcd de multiplos numeros: fold com std::gcd
	std::vector<int> numeros = {1920, 1280, 3840, 2560, 7680};
	int gcd_todos = numeros[0];
	for (int i = 1; i < (int)numeros.size(); ++i)
		gcd_todos = std::gcd(gcd_todos, numeros[i]);

	std::cout << "  GCD de todas as larguras 16:9 comuns:\n  {";
	for (std::size_t i = 0; i < numeros.size(); ++i)
		std::cout << numeros[i] << (i+1<numeros.size() ? ", " : "");
	std::cout << "}\n  gcd = " << gcd_todos
			<< "  -> unidade base de escala horizontal\n\n";

	// gcd acumulado de framerates
	std::vector<int> fps = {24, 25, 30, 48, 50, 60, 120, 144, 240};
	int gcd_fps = fps[0];
	for (std::size_t i = 1; i < fps.size(); ++i)
		gcd_fps = std::gcd(gcd_fps, fps[i]);
	std::cout << "  GCD de framerates comuns {24,25,30,48,50,60,120,144,240}:\n";
	std::cout << "  gcd = " << gcd_fps << "\n\n";

	// lcm acumulado: menor multiplo comum de todos os framerates
	// (cuidado: pode estourar int para muitos numeros)
	std::vector<int> fps2 = {24, 30, 60};
	long long lcm_fps = fps2[0];
	for (std::size_t i = 1; i < fps2.size(); ++i)
		lcm_fps = std::lcm(lcm_fps, (long long)fps2[i]);
	std::cout << "  LCM de {24, 30, 60}:\n";
	std::cout << "  lcm = " << lcm_fps
			<< "  -> sincroniza todos os tres em " << lcm_fps << " frames\n\n";

	// Relacao gcd/lcm
	std::cout << "  Relacao fundamental: gcd(a,b) * lcm(a,b) == a * b\n";
	for (auto [a,b] : std::vector<std::pair<int,int>>{
		{1920,1080},{24,30},{16,9}
	}) {
		long long lhs = (long long)std::gcd(a,b) * std::lcm(a,b);
		long long rhs = (long long)a * b;
		std::cout << "    gcd(" << a << "," << b << ") * lcm(" << a << "," << b << ") = "
				<< lhs << " == " << a << "*" << b << " = " << rhs
				<< (lhs==rhs ? "  v" : "  X") << "\n";
	}
	std::cout << "\n";
}

int main() {
	demo_algoritmo();
	demo_tabela_resolucoes();
	demo_agrupamento();
	demo_aplicacoes();
	demo_matematica();
	return 0;
}