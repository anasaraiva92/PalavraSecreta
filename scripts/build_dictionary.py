from pathlib import Path
from collections import Counter
import unicodedata
ROOT = Path(__file__).resolve().parents[1]
ORIGINAL = ROOT / "data" / "palavras.txt"
DESTINATION = ROOT / "data" / "dicionario_pt.txt"
CATEGORIES = {
    "animals": """
        gato cão rato leão tigre lobo raposa urso panda
        zebra burro mula égua cavalo vaca touro cabra
        ovelha porco javali coelho lebre macaco gorila
        chimpanzé orangotango elefante rinoceronte
        hipopótamo girafa camelo dromedário canguru
        crocodilo jacaré lagarto iguana serpente cobra
        tartaruga lagartixa salamandra camaleão
        golfinho baleia orca tubarão sardinha atum
        salmão bacalhau truta carpa dourada robalo
        pescada linguado cavala anchova enguia
        polvo lula choco camarão lagosta caranguejo
        mexilhão ostra amêijoa berbigão caracol
        lesma minhoca formiga abelha vespa mosca
        mosquito borboleta libélula gafanhoto grilo
        joaninha escaravelho aranha escorpião
        pardal melro corvo gralha pombo rola
        andorinha gaivota pelicano flamingo
        avestruz pinguim papagaio periquito canário
        rouxinol cotovia águia falcão coruja mocho
        cegonha garça pato ganso cisne peru pavão
        galinha faisão codorniz morcego esquilo
        ouriço texugo lontra doninha suricata
        ornitorrinco alforreca
    """,
    "food": """
        arroz massa pão sopa carne peixe ovo queijo
        leite nata manteiga iogurte requeijão
        maçã pera uva figo kiwi manga banana
        laranja limão tangerina clementina
        morango framboesa mirtilo amora cereja
        pêssego ameixa alperce melancia melão
        ananás abacate maracujá romã diospiro
        castanha noz amêndoa avelã pistácio
        amendoim coco marmelo
        batata cenoura cebola alho tomate alface
        pepino courgette beringela abóbora
        espinafre couve brócolo couveflor
        nabo rabanete beterraba espargo alcachofra
        ervilha feijão lentilha grão fava
        cogumelo azeitona azeite vinagre
        açúcar farinha fermento chocolate
        bolacha biscoito torrada sandes
        compota marmelada gelatina pudim
        mousse gelado suspiro merengue
        croquete rissol empada quiche
        lasanha esparguete macarrão ravioli
        canelone tagliatelle tortilha
        francesinha açorda migas feijoada
        caldeirada cataplana ensopado
        chanfana cabidela rojões bifana
        presunto chouriço farinheira alheira
        morcela salsicha mortadela
        canela orégãos manjericão coentros
        salsa hortelã alecrim açafrão
        gengibre nozmoscada pimentão
        pimenta mostarda maionese
        limonada sumo café cevada
        infusão cappuccino
    """,
    "geography": """
        portugal espanha frança itália grécia
        alemanha bélgica holanda luxemburgo
        suíça áustria polónia noruega suécia
        finlândia dinamarca islândia irlanda
        croácia sérvia roménia bulgária
        hungria eslováquia eslovénia estónia
        letónia lituânia moldávia ucrânia
        turquia geórgia arménia
        angola moçambique namíbia botsuana
        zimbabué madagáscar tanzânia quénia
        etiópia somália senegal marrocos
        argélia tunísia egito mauritânia
        canadá méxico brasil argentina chile
        uruguai paraguai bolívia colômbia
        venezuela equador suriname guiana
        cuba jamaica panamá honduras
        guatemala nicarágua
        china japão mongólia tailândia
        vietname camboja malásia indonésia
        singapura filipinas bangladeche
        paquistão afeganistão cazaquistão
        uzbequistão quirguistão tajiquistão
        austrália oceânia micronesia
        lisboa porto braga coimbra aveiro
        viseu guarda faro évora beja
        portalegre santarém setúbal
        bragança amadora sintra cascais
        oeiras almada barreiro montijo
        sesimbra mafra loures odemira
        peniche nazaré alcobaça batalha
        guimarães chaves lamego mirandela
        açores madeira funchal
        tejo douro mondego guadiana
        sado minho lima zêzere
        atlântico pacífico mediterrâneo
        himalaias pirenéus
    """,
    "technology": """
        rede rato teclado monitor ecrã
        cabo ficha disco pasta dados
        ficheiro programa código comando
        memória processador computador
        portátil servidor cliente
        internet intranet navegador
        aplicação algoritmo variável
        constante função método classe
        objeto estrutura vetor matriz
        ponteiro endereço referência
        compilador interpretador
        programação desenvolvimento
        engenharia informática tecnologia
        eletrónica eletricidade robótica
        automação automatização
        inteligência aprendizagem
        acessibilidade usabilidade
        interface plataforma sistema
        arquitetura infraestrutura
        virtualização contentorização
        criptografia encriptação
        autenticação autorização
        palavra autentificador
        certificado assinatura
        segurança cibersegurança
        vulnerabilidade confidencialidade
        disponibilidade integridade
        firewall antivírus
        protocolo ligação conexão
        encaminhamento configuração
        instalação atualização
        manutenção recuperação
        armazenamento sincronização
        replicação redundância
        digitalização documentação
        depuração compilação execução
        exceção condição repetição
        iteração recursividade
        polimorfismo encapsulamento
        herança abstração
        formulário validação
        consulta transação
        relacionamento normalização
        indexação exportação importação
        impressão impressora digitalizador
        telemóvel auscultadores
        microfone altifalante
        acessório dispositivo
        bateria carregador adaptador
        bluetooth multimédia
        resolução pixel imagem
        fotografia gravação transmissão
        videoconferência
        interoperabilidade
    """,
    "music": """
        nota som ritmo pausa clave
        escala acorde melodia harmonia
        música canção refrão estrofe
        letra verso compasso andamento
        tonalidade modulação
        afinação entoação improvisação
        composição interpretação
        instrumentação orquestração
        arranjo partitura solfejo
        semibreve mínima semínima
        colcheia semicolcheia
        fusa semifusa
        soprano contralto tenor barítono
        baixo falsete vibrato
        glissando arpejo síncope
        contratempo crescendo
        diminuendo staccato legato
        allegro adagio andante presto
        moderato pianissimo fortissimo
        metrónomo diapasão
        guitarra viola violino violoncelo
        contrabaixo bandolim cavaquinho
        harpa piano órgão cravo
        acordeão concertina harmónica
        saxofone clarinete flauta
        oboé fagote trompete trombone
        trompa tuba bombardino
        flautim xilofone marimba
        vibrafone glockenspiel
        triângulo pandeireta
        tambor timbale bateria
        castanholas maracas
        recoflauta didgeridoo
        orquestra filarmónica
        banda conjunto quarteto
        quinteto sexteto octeto
        dueto trio coro coral
        maestro compositor intérprete
        instrumentista percussionista
        saxofonista clarinetista
        violinista guitarrista
        pianista vocalista
        contrabaixista trompetista
        trombonista acordeonista
        musicólogo musicoterapia
        concerto espetáculo
        festival recital audição
        repertório discografia
        gravação sonorização
        fado rock jazz blues
        samba tango valsa
        bolero reggae metal
        gospel ópera opereta
        sinfonia sonata cantata
        serenata rapsódia
    """,
    "sports": """
        bola baliza rede pista
        campo equipa jogo golo
        prova salto corrida marcha
        treino atleta árbitro
        treinador capitão jogador
        defesa ataque guarda
        remate passe drible
        ressalto assistência
        substituição convocatória
        classificação campeonato
        torneio competição
        eliminatória qualificação
        final semifinal
        vitória derrota empate
        medalha troféu taça
        recorde pontuação
        arbitragem regulamento
        futebol futsal andebol
        basquetebol voleibol
        atletismo ciclismo
        natação triatlo duatlo
        pentatlo decatlo heptatlo
        ginástica acrobacia
        trampolim halterofilismo
        musculação culturismo
        esgrima judo karaté
        taekwondo boxe kickboxing
        wrestling canoagem
        remo vela surf
        windsurf kitesurf
        bodyboard mergulho
        patinagem hóquei
        râguebi ténis padel
        badminton squash
        golfe críquete
        basebol softbol
        bilhar snooker
        dardos xadrez
        damas automobilismo
        motociclismo karting
        escalada montanhismo
        orientação pedestrianismo
        hipismo equitação
        paraquedismo parapente
        esqui snowboard
        bobsleigh curling
        maratona estafeta
        velocista maratonista
        resistência velocidade
        flexibilidade equilíbrio
        coordenação agilidade
        aquecimento alongamento
        recuperação hidratação
        suplementação preparação
        desportivismo
    """,
    "professions": """
        juiz ator atriz poeta
        pintor cantor médico
        dentista enfermeiro
        farmacêutico veterinário
        fisioterapeuta nutricionista
        psicólogo psiquiatra
        cardiologista neurologista
        dermatologista oftalmologista
        otorrinolaringologista
        anestesista cirurgião
        pediatra ortopedista
        radiologista urologista
        endocrinologista
        terapeuta paramédico
        bombeiro polícia
        militar marinheiro
        aviador piloto
        motorista taxista
        maquinista camionista
        mecânico eletricista
        canalizador carpinteiro
        serralheiro pedreiro
        soldador torneiro
        estofador vidraceiro
        marceneiro calceteiro
        agricultor lavrador
        pescador apicultor
        jardineiro florista
        cozinheiro pasteleiro
        padeiro talhante
        empregado comerciante
        vendedor contabilista
        economista bancário
        administrador secretária
        rececionista telefonista
        assistente administrativo
        bibliotecário arquivista
        documentalista jornalista
        repórter fotógrafo
        realizador argumentista
        produtor apresentador
        locutor radialista
        tradutor intérprete
        escritor dramaturgo
        romancista ilustrador
        desenhador arquiteto
        engenheiro programador
        analista investigador
        cientista matemático
        físico químico
        biólogo geólogo
        arqueólogo historiador
        antropólogo sociólogo
        professor educador
        formador explicador
        advogado solicitador
        magistrado procurador
        notário diplomata
        embaixador consultor
        empreendedor empresário
        empreendedorismo
        cabeleireiro barbeiro
        esteticista costureira
        alfaiate sapateiro
        ourives relojoeiro
        conservador restaurador
        meteorologista
    """,
    "nature": """
        mar rio lago ilha
        onda areia rocha pedra
        terra barro lama neve
        gelo chuva vento nuvem
        sol lua céu estrela
        raio trovão relâmpago
        nevoeiro granizo orvalho
        geada tempestade furacão
        tornado ciclone vendaval
        avalanche deslizamento
        inundação terramoto
        vulcão erupção magma
        lava cratera montanha
        colina planície planalto
        vale desfiladeiro
        ravina penhasco falésia
        gruta caverna cascata
        nascente ribeira riacho
        afluente estuário
        delta oceano continente
        arquipélago península
        istmo estreito
        recife atol praia
        duna deserto savana
        tundra taiga pradaria
        floresta bosque selva
        mata arvoredo vegetação
        ecossistema biodiversidade
        sustentabilidade conservação
        reflorestação desflorestação
        fotossíntese germinação
        polinização decomposição
        semente raiz tronco
        ramo folha flor fruto
        pétala espinho rebento
        musgo líquen feto
        alga erva relva
        carvalho sobreiro
        azinheira castanheiro
        pinheiro eucalipto
        oliveira laranjeira
        macieira pereira
        figueira cerejeira
        amendoeira nogueira
        salgueiro choupo
        cipreste cedro
        abeto sequoia
        magnólia camélia
        azálea hortênsia
        margarida girassol
        tulipa orquídea
        violeta lavanda
        alfazema jasmim
        primavera verão
        outono inverno
        equinócio solstício
        atmosfera estratosfera
        troposfera hidrosfera
        biosfera litosfera
    """,
    "objects": """
        mesa cadeira banco sofá
        cama manta lençol
        almofada colchão
        armário estante gaveta
        cómoda secretária
        prateleira cabide
        cortina tapete
        carpete espelho
        candeeiro lâmpada
        relógio calendário
        quadro moldura
        fotografia retrato
        televisão rádio
        telefone campainha
        comando interruptor
        tomada extensão
        carregador pilha
        lanterna tesoura
        agulha dedal
        botão fecho
        fita cordão
        corda corrente
        cadeado fechadura
        chave dobradiça
        martelo alicate
        serrote serra
        berbequim broca
        parafuso prego
        anilha ferramenta
        chaveiro escadote
        escada balde
        vassoura esfregona
        aspirador espanador
        detergente esponja
        sabonete champô
        toalha pente
        escova navalha
        barbeador secador
        frigorífico congelador
        fogão forno
        microondas torradeira
        liquidificador batedeira
        cafeteira chaleira
        panela frigideira
        caçarola tacho
        travessa tabuleiro
        prato tigela
        copo chávena
        caneca garrafa
        jarro jarra
        talher garfo
        faca colher
        concha espátula
        saca rolha
        guardanapo toalhete
        mochila carteira
        mala estojo
        caderno bloco
        livro revista
        jornal lápis
        caneta marcador
        borracha afia
        régua esquadro
        compasso transferidor
        calculadora agrafador
        agrafo furador
        envelope dossier
        arquivador bengala
        guarda chuva
        chapéu boné
        casaco camisola
        camisa calças
        vestido saia
        gravata cinto
        sapato sandália
        pantufa sapatilha
        pulseira colar
        brinco anel
        binóculos telescópio
        microscópio termómetro
        barómetro estetoscópio
    """,
    "transport": """
        carro mota moto
        táxi metro barco
        navio avião comboio
        elétrico autocarro
        camioneta camião
        carrinha furgão
        automóvel motociclo
        motocicleta ciclomotor
        bicicleta triciclo
        quadriciclo trotineta
        ambulância atrelado
        reboque caravana
        autocaravana
        locomotiva carruagem
        vagão funicular
        teleférico elevador
        monocarril
        helicóptero hidroavião
        planador ultraleve
        dirigível aeróstato
        avioneta aeronave
        submarino transatlântico
        cargueiro petroleiro
        veleiro catamarã
        trimarã canoa
        caiaque jangada
        bote lancha
        rebocador fragata
        corveta cruzador
        contratorpedeiro
        portaaviões
        aeroporto aeródromo
        heliporto terminal
        estação paragem
        plataforma cais
        doca marina
        ancoradouro embarcadouro
        garagem estacionamento
        portagem autoestrada
        estrada avenida
        travessa rotunda
        viaduto túnel
        ponte passagem
        cruzamento entroncamento
        semáforo sinalização
        passadeira passeio
        itinerário percurso
        viagem deslocação
        circulação trânsito
        transporte mobilidade
        acessibilidade embarque
        desembarque bagagem
        bilhete passe
        reserva combustível
        gasolina gasóleo
        biodiesel hidrogénio
        motor volante
        travão acelerador
        embraiagem transmissão
        diferencial suspensão
        amortecedor carburador
        radiador alternador
        velocímetro contaquilómetros
        odómetro tacógrafo
        retrovisor paraquedas
        pneu jante
        hélice turbina
        fuselagem cockpit
        leme âncora
        navegação pilotagem
        aterragem descolagem
        descolamento
        abastecimento
        manutenção
    """,
    "culture": """
        arte dança teatro
        cinema filme museu
        livro conto fábula
        lenda mito poesia
        prosa romance novela
        crónica ensaio
        biografia autobiografia
        literatura dramaturgia
        narrativa personagem
        protagonista antagonista
        narrador argumento
        diálogo monólogo
        metáfora comparação
        personificação hipérbole
        ironia aliteração
        onomatopeia eufemismo
        sinónimo antónimo
        homónimo parónimo
        gramática ortografia
        pontuação sintaxe
        morfologia semântica
        fonética fonologia
        linguística etimologia
        vocabulário dicionário
        enciclopédia biblioteca
        hemeroteca pinacoteca
        exposição galeria
        património monumento
        arquitetura escultura
        pintura gravura
        cerâmica azulejaria
        tapeçaria artesanato
        ourivesaria marcenaria
        fotografia cinematografia
        coreografia bailado
        marioneta pantomima
        comédia tragédia
        drama tragicomédia
        documentário animação
        realização montagem
        legendagem dobragem
        iluminação cenografia
        guarda figurino
        representação interpretação
        modernismo romantismo
        realismo naturalismo
        simbolismo surrealismo
        impressionismo expressionismo
        cubismo futurismo
        classicismo neoclassicismo
        renascimento barroco
        rococó humanismo
        iluminismo filosofia
        epistemologia metafísica
        ética lógica
        estética antropologia
        sociologia psicologia
        arqueologia história
        paleontologia astronomia
        matemática geometria
        trigonometria aritmética
        álgebra estatística
        probabilidade
        termodinâmica
        eletromagnetismo
        relatividade
        investigação conhecimento
        aprendizagem educação
        alfabetização literacia
    """,
    "general": """
        amor paz vida
        alma sonho sorte
        riso choro medo
        raiva calma força
        saúde tempo noite
        tarde manhã semana
        mês ano década
        século milénio
        família amigo amizade
        carinho ternura
        afeto paixão
        respeito confiança
        esperança coragem
        bondade generosidade
        humildade honestidade
        sinceridade lealdade
        fidelidade gratidão
        paciência tolerância
        solidariedade empatia
        compaixão fraternidade
        igualdade liberdade
        justiça democracia
        cidadania inclusão
        diversidade independência
        autonomia responsabilidade
        compromisso determinação
        perseverança persistência
        resiliência superação
        motivação dedicação
        entusiasmo criatividade
        imaginação curiosidade
        inspiração inovação
        inteligência sabedoria
        prudência maturidade
        disciplina organização
        planeamento concentração
        atenção comunicação
        cooperação colaboração
        participação integração
        compreensão reconhecimento
        agradecimento
        desenvolvimento crescimento
        transformação mudança
        evolução progresso
        oportunidade possibilidade
        capacidade competência
        experiência conhecimento
        aprendizagem realização
        concretização conquista
        felicidade alegria
        tristeza saudade
        nostalgia surpresa
        admiração satisfação
        contentamento tranquilidade
        serenidade equilíbrio
        harmonia prosperidade
        abundância simplicidade
        autenticidade espontaneidade
        originalidade personalidade
        individualidade humanidade
        sensibilidade racionalidade
        espiritualidade
        disponibilidade flexibilidade
        adaptabilidade versatilidade
        profissionalismo
        pontualidade assiduidade
        produtividade eficiência
        eficácia excelência
        qualidade perfeição
        reconhecimento
        valorização celebração
        aniversário nascimento
        juventude infância
        adolescência
        envelhecimento
        continuidade renovação
        recomeço futuro
        presente passado
    """
}
ALPHABET = set(
    "abcdefghijklmnopqrstuvwxyz"
    "áàâãéêíóôõúüç"
)
def normalize(word):
    return unicodedata.normalize(
        "NFC", word.strip().lower()
    )
def valid(word):
    return (
        2 <= len(word) <= 64
        and all(char in ALPHABET for char in word)
    )
def difficulty(word):
    if 4 <= len(word) <= 6:
        return "Facil"
    if 7 <= len(word) <= 9:
        return "Medio"
    if 10 <= len(word) <= 64:
        return "Dificil"
    return "Curta"
def main():
    entries = {}
    duplicates = 0
    rejected = 0
    for category, words in CATEGORIES.items():
        for raw_word in words.split():
            word = normalize(raw_word)
            if not valid(word):
                rejected += 1
                continue
            if word in entries:
                duplicates += 1
                continue
            entries[word] = category
    thematic_count = len(entries)
    original_words = set()
    original_invalid = 0
    original_duplicates = 0
    original_added = 0
    original_text = ORIGINAL.read_text(
        encoding="utf-8-sig"
    )
    for raw_word in original_text.splitlines():
        word = normalize(raw_word)
        if not valid(word):
            original_invalid += 1
            continue
        if word in original_words:
            original_duplicates += 1
            continue
        original_words.add(word)
        if word not in entries:
            entries[word] = "general"
            original_added += 1
    if len(original_words) != 232:
        raise RuntimeError(
            "Numero inesperado de palavras originais: "
            + str(len(original_words))
        )
    if not original_words.issubset(entries):
        raise RuntimeError(
            "Palavras originais em falta"
        )
    ordered = sorted(
        entries.items(),
        key=lambda item: (
            list(CATEGORIES).index(item[1]),
            item[0]
        )
    )
    output = [
        "# Palavra Secreta - Desafio das Letras",
        "# Dicionario portugues tematico",
        "# Formato: categoria|palavra",
        ""
    ]
    output.extend(
        f"{category}|{word}"
        for word, category in ordered
    )
    DESTINATION.write_text(
        "\n".join(output) + "\n",
        encoding="utf-8",
        newline="\n"
    )
    print("Palavras tematicas unicas:", thematic_count)
    print("Duplicados tematicos removidos:", duplicates)
    print("Entradas tematicas rejeitadas:", rejected)
    print("Palavras originais validas:", len(original_words))
    print("Duplicados originais:", original_duplicates)
    print("Entradas originais invalidas:", original_invalid)
    print("Palavras originais acrescentadas:", original_added)
    print("Palavras originais preservadas:", len(original_words))
    print("TOTAL DE PALAVRAS:", len(entries))
    print("\n===== DISTRIBUICAO POR CATEGORIA =====")
    for category in CATEGORIES:
        words = [
            word for word, key in entries.items()
            if key == category
        ]
        counts = Counter(
            difficulty(word) for word in words
        )
        print(
            f"{category}: {len(words)} | "
            f"Facil: {counts['Facil']} | "
            f"Medio: {counts['Medio']} | "
            f"Dificil: {counts['Dificil']} | "
            f"Curtas: {counts['Curta']}"
        )
    counts = Counter(
        difficulty(word) for word in entries
    )
    print("\n===== DISTRIBUICAO GLOBAL =====")
    for level in ("Facil", "Medio", "Dificil", "Curta"):
        print(f"{level}: {counts[level]}")
    print(
        "Palavras com acentos ou cedilha:",
        sum(
            any(ord(char) > 127 for char in word)
            for word in entries
        )
    )
    print(
        "Meta de 1200 palavras:",
        "ATINGIDA" if len(entries) >= 1200
        else "POR COMPLETAR"
    )
    print("Preservacao do original: OK")
    print("Geracao do dicionario: OK")
if __name__ == "__main__":
    main()