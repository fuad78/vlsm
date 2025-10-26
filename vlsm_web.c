#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAX_DEPT 50
#define MAX_NAME 50

typedef struct {
    char name[MAX_NAME];
    unsigned int hosts;
    unsigned int prefix;
    unsigned int usable;
    uint32_t network;
    uint32_t broadcast;
    uint32_t gateway;
    uint32_t subnetmask;
} Dept;

uint32_t ip_to_uint(const char *ip) {
    unsigned int a,b,c,d;
    sscanf(ip,"%u.%u.%u.%u",&a,&b,&c,&d);
    return (a<<24)|(b<<16)|(c<<8)|d;
}

void uint_to_ip(uint32_t ip, char *buf) {
    sprintf(buf,"%u.%u.%u.%u",(ip>>24)&255,(ip>>16)&255,(ip>>8)&255,ip&255);
}

uint32_t prefix_to_mask(int prefix) {
    return (prefix==0)?0:0xFFFFFFFF<<(32-prefix);
}

unsigned int usable_hosts(int prefix) {
    if(prefix>=31) return 0;
    return (1<<(32-prefix)) - 2;
}

int prefix_for_hosts(unsigned int need) {
    for(int p=32;p>=0;p--) {
        if(usable_hosts(p)>=need) return p;
    }
    return -1;
}

int cmp(const void *a,const void *b) {
    Dept *x=(Dept*)a,*y=(Dept*)b;
    return y->hosts - x->hosts;
}

int main() {
    printf("Content-Type: application/json\n\n");
    
    char *query = getenv("QUERY_STRING");
    if(!query) {
        printf("{\"error\":\"No input data\"}");
        return 1;
    }
    
    char base_ip[32] = "192.168.1.0";
    int base_prefix = 24;
    int n = 0;
    Dept arr[MAX_DEPT];
    
    // Parse query string (simplified for demo)
    char *token = strtok(query, "&");
    while(token && n < MAX_DEPT) {
        if(strncmp(token, "baseip=", 7) == 0) {
            strcpy(base_ip, token + 7);
        } else if(strncmp(token, "prefix=", 7) == 0) {
            base_prefix = atoi(token + 7);
        } else if(strncmp(token, "dept", 4) == 0) {
            char *eq = strchr(token, '=');
            if(eq) {
                char *comma = strchr(eq + 1, ',');
                if(comma) {
                    *comma = '\0';
                    strcpy(arr[n].name, eq + 1);
                    arr[n].hosts = atoi(comma + 1);
                    n++;
                }
            }
        }
        token = strtok(NULL, "&");
    }
    
    qsort(arr, n, sizeof(Dept), cmp);
    
    uint32_t base = ip_to_uint(base_ip);
    uint32_t cur = base;
    
    for(int i=0;i<n;i++) {
        arr[i].prefix = prefix_for_hosts(arr[i].hosts);
        arr[i].usable = usable_hosts(arr[i].prefix);
        arr[i].subnetmask = prefix_to_mask(arr[i].prefix);
        arr[i].network = cur & arr[i].subnetmask;
        arr[i].broadcast = arr[i].network | (~arr[i].subnetmask);
        arr[i].gateway = arr[i].network + 1;
        cur = arr[i].broadcast + 1;
    }
    
    printf("{\"results\":[");
    char buf1[32],buf2[32],buf3[32],buf4[32];
    for(int i=0;i<n;i++) {
        uint_to_ip(arr[i].network, buf1);
        uint_to_ip(arr[i].broadcast, buf2);
        uint_to_ip(arr[i].gateway, buf3);
        uint_to_ip(arr[i].subnetmask, buf4);
        
        printf("%s{\"name\": \"%s\", \"hosts\": %u, \"network\": \"%s\", \"broadcast\": \"%s\", \"gateway\": \"%s\", \"mask\": \"%s\", \"usable\": %u, \"prefix\": %d}",
            i>0?",":"", arr[i].name, arr[i].hosts, buf1, buf2, buf3, buf4, arr[i].usable, arr[i].prefix);
    }
    printf("]}");
    
    return 0;
}