#include "resultbuffer.h"
#include "pending.h"
#include <string.h>
static PsResultBuffer buffer;
static PsScoreTransaction tx;
static PsScores scores;
static PsHistory history;
static unsigned passed, failed;
static const char *sp="msg_scores.txt", *hp="msg_history.txt", *pp="msg_pending.txt", *tp="msg_transaction.txt";
static void check(int ok,const char *label){printf("%s: %s\n",ok?"PASS":"FAIL",label);if(ok)++passed;else ++failed;}
static void entry(PsHistoryEntry *e,int competitive){memset(e,0,sizeof(*e));strcpy(e->timestamp,"2026-11-28 11:45:00");strcpy(e->player,"Ana");strcpy(e->winner,"Ana");strcpy(e->secret,"casa");strcpy(e->match_id,competitive?"22222222-2222-4222-8222-222222222222":"11111111-1111-4111-8111-111111111111");e->mode=competitive?PS_HISTORY_SOLO:PS_HISTORY_TRAINING;e->category=PS_CATEGORY_ALL;e->difficulty=PS_UI_EASY;e->result=PS_GAME_WON;e->attempts=1;e->word_attempts=1;e->points=competitive?10:0;}
static int capture(char *text,size_t size,int retry,int *result){FILE *f=tmpfile();size_t n;if(!f)return 0;if(retry)*result=ps_resultbuffer_retry(&buffer,f,&scores,&history,sp,hp,pp,tp);else ps_resultbuffer_message(&buffer,f,pp,tp);rewind(f);n=fread(text,1,size-1,f);text[n]=0;int ok=!ferror(f)&&feof(f);return fclose(f)==0&&ok;}
static void messages(int durable){char text[8192];int result=0;int ok=capture(text,sizeof(text),0,&result);check(ok,"Capturar mensagem");if(!ok)return;check(strstr(text,"Resolva a gravação antes de iniciar outra partida.")!=NULL,"Aviso de bloqueio");check(strstr(text,"registo de recuperação confirmado em disco.")!=NULL?durable:!durable,"Distinguir protecao em disco");check(strstr(text,"Proteção em disco não confirmada.")!=NULL?!durable:durable,"Distinguir memoria sem disco");check(strstr(text,"Não encerre a aplicação")!=NULL?!durable:durable,"Aviso de encerramento");check(strstr(text,"A gravação definitiva ainda não está confirmada.")!=NULL?durable:!durable,"Distinguir gravacao definitiva");}
int main(void){PsHistoryEntry a,b;char text[8192];int result=0;FILE *f;
ps_scores_init(&scores);ps_history_init(&history);ps_resultbuffer_init(&buffer);entry(&a,0);entry(&b,1);
check(capture(text,sizeof(text),0,&result)&&text[0]==0,"Buffer vazio sem mensagem");
check(ps_resultbuffer_store_history(&buffer,&a),"Conservar treino");messages(0);
f=fopen("msg_pending.txt.tmp","wb");if(!f)return 2;check(fputs("blocked",f)!=EOF,"Criar obstaculo");check(fclose(f)==0,"Fechar obstaculo");
check(capture(text,sizeof(text),1,&result)&&!result&&strstr(text,"Nova tentativa sem confirmação de gravação.")!=NULL,"Mensagem de falha");check(buffer.occupied,"Conservar resultado apos falha");check(remove("msg_pending.txt.tmp")==0,"Remover obstaculo");
check(ps_pending_save(&a,pp)==PS_PENDING_OK,"Criar registo duravel treino");messages(1);
check(capture(text,sizeof(text),1,&result)&&result&&strstr(text,"Nova tentativa concluída. Resultado guardado.")!=NULL,"Mensagem de sucesso treino");check(!buffer.occupied,"Libertar treino");
check(ps_scoretransaction_prepare(&tx,&b,&scores),"Preparar transacao");check(ps_resultbuffer_store_transaction(&buffer,&tx),"Conservar competitivo");messages(0);
check(ps_scoretransaction_save(&tx,tp)==PS_SCORETRANSACTION_OK,"Criar registo duravel competitivo");messages(1);
check(capture(text,sizeof(text),1,&result)&&result&&strstr(text,"Nova tentativa concluída. Resultado guardado.")!=NULL,"Mensagem de sucesso competitivo");check(!buffer.occupied,"Libertar competitivo");check(capture(text,sizeof(text),0,&result)&&text[0]==0,"Sem mensagem apos sucesso");
ps_history_free(&history);check(remove(sp)==0,"Limpar pontos");check(remove(hp)==0,"Limpar historico");printf("Aprovados: %u\nReprovados: %u\n",passed,failed);return failed?1:0;}