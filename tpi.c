//https://github.com/Tojumo/TPI.git

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

#define TAM_URL 256
#define TAM_MSJ 128

typedef struct {
	uint64_t update_id;
	uint64_t chat_id;
	uint64_t fecha; 
	char *usuario;
	char *mensaje;
	
}json_data;

struct memory {
  char *response;
  size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
  size_t realsize = nmemb;
  struct memory *mem = clientp;

  char *ptr = realloc(mem->response, mem->size + realsize + 1);
  if(!ptr)
    return 0;  /* out of memory */

  mem->response = ptr;
  memcpy(&(mem->response[mem->size]), data, realsize);
  mem->size += realsize;
  mem->response[mem->size] = 0;

  return realsize;
}

char* extraer_cadena(const char* , const char* );
uint64_t extraer_numero(const char* , const char* );

void cargar_token(char *, char *);
void enviar_msj(json_data, char*);
void registro_msj(json_data);

json_data extraer_json(char *);


int main(void)
{

  char token[TAM_MSJ];
  cargar_token("token.txt", token);
  
  char url[TAM_URL];
  snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/getUpdates", token);

  CURLcode res;
  CURL *curl = curl_easy_init();
  struct memory chunk = {0};
  json_data paquete = {0};

  if(!curl)
	return 1;
  
  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); 
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); 
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);

  while(1){
		
	res = curl_easy_perform(curl);
		
	if (res != CURLE_OK)
	{
	  printf("Error Código: %d\n", res);
	  return 1;
	}
	printf("%s\n", chunk.response);
	  
	if (strstr(chunk.response, "\"message\"")){

	  paquete = extraer_json(chunk.response);
	  registro_msj(paquete);
	  enviar_msj(paquete, token);
		
	  free(paquete.usuario);
	  free(paquete.mensaje);
	}
	  
	snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/getUpdates?offset=%llu", token, (paquete.update_id) + 1);
	curl_easy_setopt(curl, CURLOPT_URL, url);
	  
	free(chunk.response);
	chunk.response = NULL;
	chunk.size = 0; 
	  
	sleep(2);
  }
  return 0;
}


void cargar_token(char *nombre_archivo, char *token){
  FILE *stream = fopen(nombre_archivo, "r");

  if (stream == NULL){
	printf("No se pudo abrir el archivo!");
	exit(1);
  }
  fscanf(stream, "%s", token);
  fclose(stream);

}

json_data extraer_json(char *response){
  json_data json;
  json.update_id = extraer_numero(response, "\"update_id\":");

  char *chat_seccion = strstr(response, "\"chat\":");
  json.chat_id = extraer_numero(chat_seccion, "\"id\":");
  json.usuario = extraer_cadena(chat_seccion, "\"first_name\":\"");
  json.fecha = extraer_numero(chat_seccion, "\"date\":");
  json.mensaje = extraer_cadena(chat_seccion, "\"text\":\"");
	
  return json;
}
	
void enviar_msj(json_data json, char *token){
	
  char url[TAM_URL];
  char respuesta[TAM_MSJ];
  
  if (!strcmp(json.mensaje, "hola"))
  {
	snprintf(respuesta, sizeof(respuesta), "Hola,%%20%s",  json.usuario);
  }
  else if(!strcmp(json.mensaje, "chau"))
  {
	strcpy(respuesta, "chau%20pibe");
  }
  else
	return;
  
  snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/sendMessage?chat_id=%llu&text=%s", token, json.chat_id, respuesta);
  
  CURLcode res;
  CURL *curl = curl_easy_init();
  if (!curl)
  {
	printf("No pudo realizar la conexión! ");
	return;
  }
  struct memory chunk = {0};
  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); 
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); 
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
	
  res = curl_easy_perform(curl);
  if (res == CURLE_OK) 
  {
	json_data paquete = extraer_json(chunk.response);
	registro_msj(paquete);
  }

  free(paquete.usuario);
  free(paquete.mensaje);
  curl_easy_cleanup(curl);
}

void registro_msj(json_data json){
	
  FILE* stream = fopen("Registro_bot.txt", "a+");
	
  if (stream == NULL)
  {
	printf("ERROR al crear el registro.");
	exit(1);
  }
  fprintf(stream, "Hora: %llu, %s, %s\n", json.fecha, json.usuario, json.mensaje);
  fclose(stream);
}
	
char* extraer_cadena(const char *fuente, const char *referencia){
	
  char *texto = strstr(fuente, referencia);
  if (!texto)
	return NULL;
  texto += strlen(referencia);
  char *fin = strchr(texto, '"');
  if (!fin)
	return NULL;
  int tamaño = fin - texto;
	
  char *cadena = malloc(tamaño + 1);
  strncpy(cadena, texto, tamaño);
  cadena[tamaño] = '\0';
	
  return cadena;
}

uint64_t extraer_numero(const char *texto, const char *referencia){

  char* cadena = strstr(texto, referencia);
  if (!cadena)
	return 0;
  cadena += strlen(referencia);

  return strtoull(cadena, NULL, 10);
}
