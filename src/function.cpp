/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   function.cpp                                      :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:30:38 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:30:47 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <functional>
#include <vector>
#include <unordered_map>
#include <string>
#include <memory>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <typeinfo>

// =====================================================================
//  PARTE 1 -- Eventos do jogo
//
//  std::function<void(const Event&)> e o tipo que "apaga" a diferenca
//  entre funcao livre, lambda e metodo de classe. Todos viram o mesmo
//  tipo de objeto chamavel -- isso e' type erasure.
//
//  Custo: std::function armazena o callable internamente. Para callables
//  pequenos (ponteiro de funcao, lambda sem capturas), usa SSO (small
//  buffer optimization) -- zero heap. Para callables grandes (lambda com
//  muitas capturas, std::bind), pode alocar no heap.
// =====================================================================

// Tipos de evento -- usados como chave no EventBus
enum class TipoEvento {
	ColisaoDetectada,
	JogadorMoveu,
	InimigoDerrotado,
	PontuacaoAtualizada,
	GameOver,
};

std::string str(TipoEvento t) {
	switch (t) {
		case TipoEvento::ColisaoDetectada:    return "ColisaoDetectada";
		case TipoEvento::JogadorMoveu:        return "JogadorMoveu";
		case TipoEvento::InimigoDerrotado:    return "InimigoDerrotado";
		case TipoEvento::PontuacaoAtualizada: return "PontuacaoAtualizada";
		case TipoEvento::GameOver:            return "GameOver";
	} return "?";
}

// Payload do evento -- dados que viajam com o evento
struct Evento {
	TipoEvento  tipo;
	std::string origem;         // quem disparou
	float       x = 0, y = 0;  // posicao (se relevante)
	int         valor = 0;      // pontos, dano, etc.
	std::string mensagem;       // texto livre
};

// =====================================================================
//  PARTE 2 -- EventBus
//
//  O tipo do listener e' std::function<void(const Evento&)>.
//  Isso aceita QUALQUER callable com essa assinatura:
//    - funcao livre:     void fn(const Evento&)
//    - lambda:           [&](const Evento&) { ... }
//    - metodo de classe: &MinhaClasse::onEvento  (via lambda ou bind)
//    - objeto chamavel:  struct com operator()(const Evento&)
// =====================================================================

using Listener    = std::function<void(const Evento&)>;
using ListenerID  = int;

class EventBus {
	struct Inscricao {
		ListenerID id;
		Listener   fn;
		std::string descricao;   // para debug: "lambda@SistemaFisica", etc.
	};

	std::unordered_map<int, std::vector<Inscricao>> listeners_;
	ListenerID proximo_id_ = 1;
	int total_disparos_    = 0;

public:
	// Inscreve um listener para um tipo de evento.
	// Retorna um ID para poder cancelar a inscricao depois.
	ListenerID inscrever(TipoEvento tipo,
						Listener fn,
						std::string descricao = "") {
		ListenerID id = proximo_id_++;
		listeners_[static_cast<int>(tipo)].push_back({id, std::move(fn),
													std::move(descricao)});
		return id;
	}

	// Cancela a inscricao de um listener pelo ID
	void cancelar(TipoEvento tipo, ListenerID id) {
		auto& vec = listeners_[static_cast<int>(tipo)];
		vec.erase(std::remove_if(vec.begin(), vec.end(),
			[id](const Inscricao& s){ return s.id == id; }), vec.end());
	}

	// Dispara o evento para todos os listeners inscritos
	void publicar(Evento ev) {
		auto it = listeners_.find(static_cast<int>(ev.tipo));
		if (it == listeners_.end()) return;
		for (const auto& s : it->second) {
			s.fn(ev);   // chama o std::function -- despacho uniforme
			++total_disparos_;
		}
	}

	// Inspeciona quem esta' ouvindo
	void status() const {
		std::cout << "\n  [EventBus] listeners ativos:\n";
		for (const auto& [tipo_int, vec] : listeners_) {
			if (vec.empty()) continue;
			std::cout << "    " << str(static_cast<TipoEvento>(tipo_int))
					<< " (" << vec.size() << "):\n";
			for (const auto& s : vec)
				std::cout << "      #" << s.id << "  " << s.descricao << "\n";
		}
		std::cout << "  Total disparos acumulados: " << total_disparos_ << "\n\n";
	}
};

// =====================================================================
//  PARTE 3 -- Sistemas do jogo (classes com metodos listener)
// =====================================================================

// Sistema de Fisica: detecta colisoes e reage
class SistemaFisica {
	int colisoes_processadas_ = 0;

public:
	// Metodo normal de instancia -- precisa de lambda ou bind para virar Listener
	void onColisao(const Evento& ev) {
		++colisoes_processadas_;
		std::cout << "  [Fisica]   colisao entre " << ev.origem
				<< " em (" << ev.x << "," << ev.y << ")"
				<< "  dano=" << ev.valor << "\n";
	}

	void onGameOver(const Evento& ev) {
		std::cout << "  [Fisica]   pausando simulacao -- " << ev.mensagem << "\n";
	}

	int colisoes() const { return colisoes_processadas_; }
};

// Sistema de Audio: toca sons em resposta a eventos
class SistemaAudio {
	std::vector<std::string> fila_sons_;

public:
	void tocarSom(const std::string& som) {
		fila_sons_.push_back(som);
		std::cout << "  [Audio]    tocando: " << som << "\n";
	}

	void onColisao(const Evento& ev) {
		tocarSom(ev.valor > 50 ? "explosion.wav" : "hit.wav");
	}

	void onInimigoDerrotado(const Evento& ev) {
		tocarSom("victory_sting.wav");
		std::cout << "             inimigo: " << ev.mensagem << "\n";
	}

	void onGameOver(const Evento&) { tocarSom("game_over.wav"); }

	const std::vector<std::string>& fila() const { return fila_sons_; }
};

// Sistema de UI: atualiza HUD
class SistemaUI {
	int pontuacao_exibida_ = 0;

public:
	void onPontuacao(const Evento& ev) {
		pontuacao_exibida_ += ev.valor;
		std::cout << "  [UI]       HUD pontuacao -> " << pontuacao_exibida_
				<< " (+" << ev.valor << ")\n";
	}

	void onGameOver(const Evento& ev) {
		std::cout << "  [UI]       exibindo tela final -- " << ev.mensagem << "\n";
		std::cout << "             pontuacao final: " << pontuacao_exibida_ << "\n";
	}

	int pontuacao() const { return pontuacao_exibida_; }
};

// =====================================================================
//  DEMO 1 -- os quatro tipos de callable que std::function aceita
// =====================================================================

// Funcao livre global -- o tipo mais simples
void log_global(const Evento& ev) {
	std::cout << "  [LOG]      " << str(ev.tipo)
			<< " | origem=" << ev.origem << "\n";
}

// Objeto chamavel (functor) -- struct com operator()
struct AuditorDeSeguranca {
	std::string alvo;
	int alertas = 0;

	void operator()(const Evento& ev) {
		if (ev.origem == alvo || ev.valor > 1000) {
			++alertas;
			std::cout << "  [AUDITORIA] ALERTA #" << alertas
					<< " -- evento suspeito de " << ev.origem << "\n";
		}
	}
};

void demo_tipos_callable() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- Quatro tipos de callable no std::function\n";
	std::cout << "=====================================================\n\n";

	EventBus bus;

	// 1) Funcao livre -- converte diretamente para std::function
	bus.inscrever(TipoEvento::JogadorMoveu, log_global, "funcao livre: log_global");

	// 2) Lambda sem captura -- equivale a funcao livre, SSO garante zero heap
	bus.inscrever(TipoEvento::JogadorMoveu,
		[](const Evento& ev) {
			std::cout << "  [Lambda1]  jogador em ("
					<< ev.x << "," << ev.y << ")\n";
		}, "lambda sem captura");

	// 3) Lambda COM captura -- captura variaveis do escopo externo
	int passo_atual = 42;
	bus.inscrever(TipoEvento::JogadorMoveu,
		[passo_atual](const Evento& ev) {
			std::cout << "  [Lambda2]  passo=" << passo_atual
					<< " destino=(" << ev.x << "," << ev.y << ")\n";
		}, "lambda com captura [passo_atual]");

	// 4) Metodo de classe -- envolto em lambda que captura 'this'
	//    (alternativa: std::bind(&Classe::metodo, instancia, _1))
	SistemaFisica fisica;
	bus.inscrever(TipoEvento::JogadorMoveu,
		[&fisica](const Evento& ev) { fisica.onColisao(ev); },
		"metodo: SistemaFisica::onColisao (via lambda)");

	// 5) Functor (objeto com operator()) -- copiado para dentro do std::function
	AuditorDeSeguranca auditor{"hacker", 0};
	bus.inscrever(TipoEvento::JogadorMoveu,
		auditor,   // std::function faz copia do functor
		"functor: AuditorDeSeguranca");

	bus.status();

	std::cout << "  Publicando JogadorMoveu:\n";
	bus.publicar({TipoEvento::JogadorMoveu, "jogador1", 10.5f, 3.2f, 0, ""});

	std::cout << "\n  Todos os 5 callables foram invocados pelo mesmo\n"
			<< "  loop: for(auto& s : listeners_) s.fn(ev);\n"
			<< "  std::function apagou as diferencas de tipo.\n\n";
}

// =====================================================================
//  DEMO 2 -- jogo completo: inscricao, disparo e cancelamento
// =====================================================================
void demo_jogo_completo() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Sessao de jogo completa\n";
	std::cout << "=====================================================\n\n";

	EventBus bus;
	SistemaFisica fisica;
	SistemaAudio  audio;
	SistemaUI     ui;

	// Inscricao de todos os sistemas
	bus.inscrever(TipoEvento::ColisaoDetectada,
		[&fisica](const Evento& ev){ fisica.onColisao(ev); },
		"Fisica::onColisao");
	bus.inscrever(TipoEvento::ColisaoDetectada,
		[&audio](const Evento& ev){ audio.onColisao(ev); },
		"Audio::onColisao");

	bus.inscrever(TipoEvento::InimigoDerrotado,
		[&audio](const Evento& ev){ audio.onInimigoDerrotado(ev); },
		"Audio::onInimigoDerrotado");

	bus.inscrever(TipoEvento::PontuacaoAtualizada,
		[&ui](const Evento& ev){ ui.onPontuacao(ev); },
		"UI::onPontuacao");

	// Log global ouve TUDO
	auto id_log_colisao = bus.inscrever(TipoEvento::ColisaoDetectada,
		log_global, "funcao livre: log_global");

	bus.inscrever(TipoEvento::GameOver,
		[&fisica](const Evento& ev){ fisica.onGameOver(ev); }, "Fisica::onGameOver");
	bus.inscrever(TipoEvento::GameOver,
		[&audio](const Evento& ev){ audio.onGameOver(ev); },  "Audio::onGameOver");
	bus.inscrever(TipoEvento::GameOver,
		[&ui](const Evento& ev){ ui.onGameOver(ev); },        "UI::onGameOver");

	bus.status();

	// -- Sequencia de eventos -----------------------------------------
	std::cout << "  --- frame 01: colisao leve ---\n";
	bus.publicar({TipoEvento::ColisaoDetectada, "projetil", 5.0f, 3.0f, 20, ""});

	std::cout << "\n  --- frame 04: colisao pesada ---\n";
	bus.publicar({TipoEvento::ColisaoDetectada, "boss", 12.f, 8.f, 75, ""});

	// Cancela o log de colisao (ex: modo silencioso para performance)
	std::cout << "\n  Cancelando listener #" << id_log_colisao
			<< " (log_global de colisoes)...\n";
	bus.cancelar(TipoEvento::ColisaoDetectada, id_log_colisao);

	std::cout << "\n  --- frame 07: inimigo derrotado ---\n";
	bus.publicar({TipoEvento::InimigoDerrotado, "jogador1", 0,0, 0, "Goblin Rei"});
	bus.publicar({TipoEvento::PontuacaoAtualizada, "sistema", 0,0, 150, ""});

	std::cout << "\n  --- frame 10: colisao (sem log -- cancelado) ---\n";
	bus.publicar({TipoEvento::ColisaoDetectada, "meteoro", 20.f, 1.f, 999, ""});
	bus.publicar({TipoEvento::PontuacaoAtualizada, "sistema", 0,0, 50, ""});

	std::cout << "\n  --- game over ---\n";
	bus.publicar({TipoEvento::GameOver, "sistema", 0,0, 0, "Voce perdeu!"});

	bus.status();

	std::cout << "  Resumo dos sistemas:\n"
			<< "    Fisica: " << fisica.colisoes() << " colisoes processadas\n"
			<< "    UI:     pontuacao final = " << ui.pontuacao() << "\n"
			<< "    Audio:  " << audio.fila().size() << " sons tocados\n\n";
}

// =====================================================================
//  DEMO 3 -- custo de std::function: SSO vs heap allocation
// =====================================================================
void demo_custo() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- Custo de std::function: sizeof e SSO\n";
	std::cout << "=====================================================\n\n";

	using Fn = std::function<void(const Evento&)>;

	std::cout << "  sizeof(std::function<void(const Evento&)>) = "
			<< sizeof(Fn) << " bytes\n\n";

	// Mede tempo de chamada: funcao livre vs lambda vs std::function
	const int N = 1'000'000;
	Evento ev{TipoEvento::JogadorMoveu, "bench", 1,1,1,""};
	volatile int sink = 0;

	// Funcao livre direta -- usamos lambda vazia para nao imprimir 1M linhas
	auto noop = [](const Evento&){};
	auto t0 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < N; ++i) { noop(ev); sink++; }
	auto t1 = std::chrono::high_resolution_clock::now();

	// Via std::function (lambda sem captura -- SSO, sem heap)
	Fn fn_lambda = [](const Evento&){ };
	auto t2 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < N; ++i) { fn_lambda(ev); sink++; }
	auto t3 = std::chrono::high_resolution_clock::now();

	// Via std::function wrappando lambda sem captura
	Fn fn_livre = [](const Evento&){};
	auto t4 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < N; ++i) { fn_livre(ev); sink++; }
	auto t5 = std::chrono::high_resolution_clock::now();

	auto us = [](auto a, auto b) {
		return std::chrono::duration<double,std::micro>(b-a).count();
	};

	std::cout << std::fixed << std::setprecision(1);
	std::cout << "  " << N/1000 << "k chamadas (saida suprimida):\n\n";
	std::cout << "    chamada direta (noop)        : "
			<< std::setw(10) << us(t0,t1) << " us\n";
	std::cout << "    std::function<lambda s/captura>: "
			<< std::setw(10) << us(t2,t3) << " us\n";
	std::cout << "    std::function<lambda livre>  : "
			<< std::setw(10) << us(t4,t5) << " us\n\n";

	std::cout << "  O overhead da std::function vem de:\n"
			<< "    1. Indirecao via ponteiro de funcao virtual interno\n"
			<< "    2. Possivel heap allocation para callables grandes\n"
			<< "    3. SSO (small buffer optimization) evita heap para\n"
			<< "       lambdas sem captura e ponteiros de funcao\n\n"
			<< "  Para hot paths: use templates com conceitos ou\n"
			<< "  armazene std::function fora do loop critico.\n\n";
}

// =====================================================================
//  DEMO 4 -- std::function como campo de struct: callbacks configuráveis
// =====================================================================
void demo_campo_struct() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- std::function como campo: inimigo configuravel\n";
	std::cout << "=====================================================\n\n";

	// Inimigo cujo comportamento e' injetado via std::function
	struct Inimigo {
		std::string nome;
		int         hp;
		// Comportamentos injetaveis -- sem heranca, sem virtual
		std::function<void(Inimigo&, int)>          ao_receber_dano;
		std::function<void(Inimigo&, EventBus&)>    ao_morrer;
	};

	EventBus bus;
	bus.inscrever(TipoEvento::InimigoDerrotado, log_global, "log_global");
	bus.inscrever(TipoEvento::PontuacaoAtualizada,
		[](const Evento& ev){
			std::cout << "  [Placar]   +" << ev.valor << " pontos!\n";
		}, "lambda placar");

	// Comportamento do goblin: simples, sem reacao especial ao dano
	auto dano_padrao = [](Inimigo& self, int dano) {
		self.hp -= dano;
		std::cout << "  [" << self.nome << "] recebeu " << dano
				<< " de dano. HP: " << self.hp << "\n";
	};

	// Comportamento do boss: rage ao ficar com hp baixo
	auto dano_boss = [](Inimigo& self, int dano) {
		self.hp -= dano;
		std::cout << "  [" << self.nome << "] recebeu " << dano
				<< " de dano. HP: " << self.hp;
		if (self.hp < 30) std::cout << "  << RAGE MODE ATIVADO >>";
		std::cout << "\n";
	};

	auto morte_goblin = [](Inimigo& self, EventBus& bus) {
		std::cout << "  [" << self.nome << "] morreu. Simples.\n";
		bus.publicar({TipoEvento::InimigoDerrotado, self.nome, 0,0,0, self.nome});
		bus.publicar({TipoEvento::PontuacaoAtualizada, "sistema", 0,0, 10, ""});
	};

	auto morte_boss = [](Inimigo& self, EventBus& bus) {
		std::cout << "  [" << self.nome << "] DERROTADO! Cutscene de vitoria.\n";
		bus.publicar({TipoEvento::InimigoDerrotado, self.nome, 0,0,0, self.nome});
		bus.publicar({TipoEvento::PontuacaoAtualizada, "sistema", 0,0, 500, ""});
	};

	// Cria inimigos com comportamentos diferentes -- sem heranca
	Inimigo goblin{"Goblin", 30, dano_padrao, morte_goblin};
	Inimigo boss  {"Dragao Boss", 100, dano_boss, morte_boss};

	std::cout << "  Atacando o Goblin:\n";
	goblin.ao_receber_dano(goblin, 15);
	goblin.ao_receber_dano(goblin, 20);
	if (goblin.hp <= 0) goblin.ao_morrer(goblin, bus);

	std::cout << "\n  Atacando o Boss:\n";
	boss.ao_receber_dano(boss, 40);
	boss.ao_receber_dano(boss, 40);
	boss.ao_receber_dano(boss, 30);
	if (boss.hp <= 0) boss.ao_morrer(boss, bus);

	std::cout << "\n  Mesma struct Inimigo, comportamentos totalmente diferentes\n"
			<< "  injetados via std::function -- padrao 'strategy' sem heranca.\n\n";
}

int main() {
	demo_tipos_callable();
	demo_jogo_completo();
	demo_custo();
	demo_campo_struct();
	return 0;
}