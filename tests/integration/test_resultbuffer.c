#include "resultbuffer.h"
#include "pending.h"
#include "scorefile.h"
#include "historyfile.h"
#include <string.h>
static PsResultBuffer buffer;
static PsScoreTransaction tx, loaded;
static PsScores scores, disk;
static PsHistory history, disk_history;
static unsigned passed, failed;
static const char *sp="rb_scores.txt", *hp="rb_history.txt", *pp="rb_pending.txt", *tp="rb_transaction.txt";
static void check(int ok,const char *label){printf("%s: %s\n",ok?"PASS":"FAIL",label);if(ok)++passed;else ++failed;}
static int fixture(const char *p){FILE *f=fopen(p,"wb");if(!f)return 0;int ok=fputs("blocked",f)!=EOF;return fclose(f)==0 && ok;}
static int retry(void){return ps_resultbuffer_retry(&buffer,stdout,&scores,&history,sp,hp,pp,tp);}
static void entry(PsHistoryEntry *e,int competitive,const char *id){memset(e,0,sizeof(*e));strcpy(e->timestamp,"2026-11-28 11:45:00");strcpy(e->player,"Ana");strcpy(e->winner,"Ana");strcpy(e->secret,"casa");strcpy(e->match_id,id);e->mode=competitive?PS_HISTORY_SOLO:PS_HISTORY_TRAINING;e->category=PS_CATEGORY_ALL;e->difficulty=PS_UI_EASY;e->result=PS_GAME_WON;e->attempts=1;e->word_attempts=1;e->points=competitive?10:0;}
int main(void){
 PsHistoryEntry a,b,bad,pending;
 const PsScoreEntry *score;
 ps_scores_init(&scores);ps_scores_init(&disk);ps_history_init(&history);ps_history_init(&disk_history);
 ps_resultbuffer_init(&buffer);
 check(!buffer.occupied && !buffer.competitive,"Inicializacao");check(!retry(),"Rejeitar tentativa vazia");
 entry(&a,0,"11111111-1111-4111-8111-111111111111");entry(&b,1,"22222222-2222-4222-8222-222222222222");bad=a;bad.match_id[0]=0;
 check(!ps_resultbuffer_store_history(NULL,&a),"Rejeitar buffer nulo");check(!ps_resultbuffer_store_history(&buffer,NULL),"Rejeitar entrada nula");check(!ps_resultbuffer_store_history(&buffer,&bad),"Rejeitar UUID vazio");check(!ps_resultbuffer_store_history(&buffer,&b),"Rejeitar pontos em historico simples");
 check(ps_resultbuffer_store_history(&buffer,&a),"Conservar treino");check(buffer.occupied && !buffer.competitive,"Estado treino");check(!ps_resultbuffer_store_history(&buffer,&a),"Impedir substituicao");check(!strcmp(buffer.entry.match_id,a.match_id),"Preservar UUID treino");
 check(!ps_resultbuffer_retry(&buffer,stdout,&scores,&history,hp,hp,pp,tp),"Rejeitar caminhos coincidentes");
 check(fixture("rb_pending.txt.tmp"),"Criar obstaculo inicial treino");check(!retry(),"Falha inicial treino");check(buffer.occupied && history.count==0,"Treino conservado sem historico");check(ps_pending_load(&pending,pp)==PS_PENDING_NOT_FOUND,"Sem registo duravel treino");check(remove("rb_pending.txt.tmp")==0,"Retirar obstaculo treino");
 check(retry(),"Recuperar treino");check(!buffer.occupied && history.count==1,"Treino confirmado e memoria livre");check(ps_history_find_id(&history,a.match_id)!=NULL,"UUID treino guardado");check(!retry() && history.count==1,"Sem repeticao treino");
 check(ps_scoretransaction_prepare(&tx,&b,&scores),"Preparar transacao");check(!ps_resultbuffer_store_transaction(&buffer,NULL),"Rejeitar transacao nula");check(ps_resultbuffer_store_transaction(&buffer,&tx),"Conservar transacao");check(buffer.occupied && buffer.competitive,"Estado competitivo");check(!ps_resultbuffer_store_history(&buffer,&a),"Impedir substituicao competitiva");
 check(fixture("rb_transaction.txt.tmp"),"Criar obstaculo inicial competitivo");check(!retry(),"Falha inicial competitiva");check(buffer.occupied && ps_scoretransaction_equal(&buffer.transaction,&tx),"Transacao integral conservada");check(ps_scoretransaction_load(&loaded,tp)==PS_SCORETRANSACTION_NOT_FOUND,"Sem registo duravel competitivo");check(remove("rb_transaction.txt.tmp")==0,"Retirar obstaculo competitivo");
 check(ps_scoretransaction_save(&tx,tp)==PS_SCORETRANSACTION_OK,"Simular registo duravel correspondente");check(retry(),"Recuperar transacao duravel");check(!buffer.occupied && history.count==2,"Transacao confirmada");score=ps_scores_find(&scores,"Ana");check(score && score->points==10,"Dez pontos atribuidos");check(ps_history_find_id(&history,b.match_id)!=NULL,"UUID competitivo guardado");
 check(ps_resultbuffer_store_transaction(&buffer,&tx),"Simular repeticao confirmada");check(retry(),"Repetir transacao sem duplicar");score=ps_scores_find(&scores,"Ana");check(score && score->points==10 && history.count==2,"Sem duplicacao");
 check(ps_scores_load(&disk,sp)==PS_SCOREFILE_OK,"Ler pontos em disco");check(ps_scoretransition_equal(&disk,&scores),"Pontos em disco iguais");check(ps_history_load(&disk_history,hp)==PS_HISTORYFILE_OK,"Ler historico em disco");check(disk_history.count==2,"Dois registos em disco");
 ps_resultbuffer_clear(&buffer);check(!buffer.occupied && !buffer.competitive && !buffer.entry.match_id[0],"Limpeza integral");ps_history_free(&history);ps_history_free(&disk_history);check(remove(sp)==0,"Limpar pontos");check(remove(hp)==0,"Limpar historico");printf("Aprovados: %u\nReprovados: %u\n",passed,failed);return failed?1:0;
}