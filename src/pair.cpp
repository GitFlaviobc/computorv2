/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   pair.cpp                                          :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:27:32 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:27:38 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <string>

// ─── Tipo alias ───────────────────────────────────────────────────────────────
// std::pair<double,double> representa um ponto (x, y).
// Antes do C++17 você precisava de p.first e p.second — verboso e opaco.
// Com structured bindings: auto [x, y] = p; — claro e sem custo.
using Ponto = std::pair<double, double>;

// ─── Utilitários geométricos ──────────────────────────────────────────────────

// Distância euclidiana entre dois pontos.
// Structured binding desestrutura cada par direto na assinatura da lógica.
double distancia(const Ponto& a, const Ponto& b) {
	auto [x1, y1] = a;      // C++17: desestrutura sem nomear membros
	auto [x2, y2] = b;
	return std::hypot(x2 - x1, y2 - y1);   // hypot evita overflow em x²+y²
}

// Ponto médio entre dois pontos.
Ponto meio(const Ponto& a, const Ponto& b) {
	auto [x1, y1] = a;
	auto [x2, y2] = b;
	return {(x1 + x2) / 2.0, (y1 + y2) / 2.0};
}

// Translada um ponto por um vetor (dx, dy) — também um pair.
Ponto transladar(const Ponto& p, const Ponto& delta) {
	auto [x,  y ] = p;
	auto [dx, dy] = delta;
	return {x + dx, y + dy};
}

// Rotaciona um ponto em torno da origem por `angulo` radianos.
Ponto rotacionar(const Ponto& p, double angulo) {
	auto [x, y] = p;
	return {
		x * std::cos(angulo) - y * std::sin(angulo),
		x * std::sin(angulo) + y * std::cos(angulo)
	};
}

// ─── Impressão ────────────────────────────────────────────────────────────────
std::string fmt(const Ponto& p) {
	auto [x, y] = p;
	std::ostringstream ss;
	ss << std::fixed << std::setprecision(3)
	<< "(" << std::setw(7) << x << ", " << std::setw(7) << y << ")";
	return ss.str();
}

// ─── DEMO 1 — structured bindings: antes vs depois ───────────────────────────
void demo_bindings() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 1 — Structured bindings: antes vs depois C++17\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	Ponto A = {3.0, 4.0};
	Ponto B = {7.0, 1.0};

	// Pré-C++17: opaco — o que é .first aqui? X? latitude? ID?
	double dist_old = std::sqrt(
		std::pow(B.first  - A.first,  2) +
		std::pow(B.second - A.second, 2)
	);

	// C++17: intenção clara nos nomes
	auto [ax, ay] = A;
	auto [bx, by] = B;
	double dist_new = std::hypot(bx - ax, by - ay);

	std::cout << "Ponto A = " << fmt(A) << "\n";
	std::cout << "Ponto B = " << fmt(B) << "\n\n";
	std::cout << "  .first/.second (pré-C++17) : dist = " << dist_old << "\n";
	std::cout << "  auto [x,y]     (C++17)     : dist = " << dist_new << "\n";
	std::cout << "  Resultado idêntico, código legível.\n\n";

	// Binding por referência: modifica o pair original
	auto& [rx, ry] = A;
	rx *= 2;  ry *= 2;
	std::cout << "  A após auto& [rx,ry] com rx*=2, ry*=2 : " << fmt(A) << "\n";
	std::cout << "  (modificou o pair original em memória)\n\n";

	A = {3.0, 4.0};  // restaura para os próximos demos
}

// ─── DEMO 2 — operações geométricas ─────────────────────────────────────────
void demo_geometria() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 2 — Operações geométricas com pair\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	Ponto origem = {0.0, 0.0};
	Ponto A      = {3.0, 4.0};
	Ponto B      = {7.0, 1.0};

	std::cout << std::fixed << std::setprecision(3);
	std::cout << "  A              = " << fmt(A) << "\n";
	std::cout << "  B              = " << fmt(B) << "\n\n";

	std::cout << "  dist(origem,A) = " << distancia(origem, A) << "  (clássico 3-4-5)\n";
	std::cout << "  dist(A, B)     = " << distancia(A, B) << "\n";
	std::cout << "  meio(A, B)     = " << fmt(meio(A, B)) << "\n\n";

	Ponto A_movido = transladar(A, {-3.0, -4.0});   // leva A à origem
	std::cout << "  transladar(A, {-3,-4}) = " << fmt(A_movido) << "  (= origem)\n";

	// Rotaciona B por 90° (π/2 rad) em torno da origem
	// (x,y) → (-y, x)
	const double PI = std::acos(-1.0);
	Ponto B_rot = rotacionar(B, PI / 2.0);
	std::cout << "  rotacionar(B, 90°)     = " << fmt(B_rot)
			<< "  (x,y)→(-y,x)\n\n";
}

// ─── DEMO 3 — pair em containers e algoritmos ────────────────────────────────
void demo_containers() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 3 — pair em containers e algoritmos\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	std::vector<Ponto> nuvem = {
		{1.0, 2.0}, {-3.0, 5.0}, {4.0, -1.0},
		{0.0, 0.0}, {6.0,  3.0}, {-2.0, -4.0}
	};

	Ponto referencia = {2.0, 1.0};

	// Encontra o ponto mais próximo da referência usando structured binding no lambda
	auto mais_proximo = *std::min_element(nuvem.begin(), nuvem.end(),
		[&](const Ponto& p, const Ponto& q) {
			return distancia(p, referencia) < distancia(q, referencia);
		});

	// Encontra o par de pontos com a menor distância entre si (O(n²))
	double menor_dist = std::numeric_limits<double>::max();
	Ponto  par_a, par_b;

	for (std::size_t i = 0; i < nuvem.size(); ++i) {
		for (std::size_t j = i + 1; j < nuvem.size(); ++j) {
			double d = distancia(nuvem[i], nuvem[j]);
			if (d < menor_dist) {
				menor_dist = d;
				par_a = nuvem[i];
				par_b = nuvem[j];
			}
		}
	}

	// Ordena nuvem por distância à origem — structured binding no comparador
	std::vector<Ponto> ordenada = nuvem;
	Ponto orig = {0.0, 0.0};
	std::sort(ordenada.begin(), ordenada.end(),
		[&orig](const Ponto& p, const Ponto& q) {
			return distancia(p, orig) < distancia(q, orig);
		});

	std::cout << "  Nuvem de pontos:\n";
	for (const auto& p : nuvem)
		std::cout << "    " << fmt(p) << "  dist_origem=" << distancia(orig, p) << "\n";

	std::cout << "\n  Referência: " << fmt(referencia) << "\n";
	std::cout << "  Mais próximo da referência: " << fmt(mais_proximo)
			<< "  (dist=" << distancia(mais_proximo, referencia) << ")\n";

	std::cout << "\n  Par com menor distância entre si:\n";
	std::cout << "    " << fmt(par_a) << " ↔ " << fmt(par_b)
			<< "  dist=" << menor_dist << "\n";

	std::cout << "\n  Nuvem ordenada por distância à origem:\n";
	for (const auto& [x, y] : ordenada)             // structured binding no range-for!
		std::cout << "    (" << std::setw(6) << x << ", " << std::setw(6) << y
				<< ")  dist=" << std::hypot(x, y) << "\n";
	std::cout << "\n";
}

// ─── DEMO 4 — pair como retorno múltiplo ─────────────────────────────────────
// pair é idiomático para retornar dois valores sem criar uma struct nova.
std::pair<double, double> bounding_box_raio(const std::vector<Ponto>& pts) {
	// Retorna {distância mínima à origem, distância máxima à origem}
	double dmin = std::numeric_limits<double>::max();
	double dmax = 0.0;
	for (const auto& [x, y] : pts) {
		double d = std::hypot(x, y);
		dmin = std::min(dmin, d);
		dmax = std::max(dmax, d);
	}
	return {dmin, dmax};    // construção implícita do pair
}

void demo_retorno_multiplo() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 4 — pair como retorno múltiplo de função\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	std::vector<Ponto> pts = {{1,2},{-3,5},{4,-1},{6,3},{-2,-4}};

	// Structured binding no retorno da função — o uso mais elegante
	auto [r_min, r_max] = bounding_box_raio(pts);

	std::cout << "  Raio mínimo (ponto mais perto da origem) : " << r_min << "\n";
	std::cout << "  Raio máximo (ponto mais longe da origem) : " << r_max << "\n";
	std::cout << "  Anel que contém todos os pontos          : ["
			<< r_min << ", " << r_max << "]\n\n";
	std::cout << "  auto [r_min, r_max] = bounding_box_raio(pts);\n";
	std::cout << "  ↑ desestrutura o pair retornado — sem .first/.second\n\n";
}

int main() {
	demo_bindings();
	demo_geometria();
	demo_containers();
	demo_retorno_multiplo();
	return 0;
}