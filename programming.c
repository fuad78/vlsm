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
    return y->hosts - x->hosts; // descending
}

int main() {
    char base_ip[32];
    int base_prefix;
    int n;

    printf("Enter Base Network (e.g. 192.168.1.0): ");
    scanf("%s", base_ip);
    printf("Enter Base Prefix (e.g. 24): ");
    scanf("%d", &base_prefix);

    printf("Enter number of departments: ");
    scanf("%d", &n);

    Dept arr[MAX_DEPT];

    for(int i=0;i<n;i++) {
        printf("Enter name for department %d: ", i+1);
        scanf("%s", arr[i].name);
        printf("Enter required hosts for %s: ", arr[i].name);
        scanf("%u", &arr[i].hosts);
    }

    // sort by host requirement
    qsort(arr, n, sizeof(Dept), cmp);

    uint32_t base = ip_to_uint(base_ip);
    uint32_t cur = base;

    for(int i=0;i<n;i++) {
        arr[i].prefix = prefix_for_hosts(arr[i].hosts);
        arr[i].usable = usable_hosts(arr[i].prefix);
        arr[i].subnetmask = prefix_to_mask(arr[i].prefix);
        arr[i].network = cur & arr[i].subnetmask;
        arr[i].broadcast = arr[i].network | (~arr[i].subnetmask);
        arr[i].gateway = arr[i].network + 1; // first usable host
        cur = arr[i].broadcast + 1; // next subnet start
    }

    printf("\n%-12s %-6s %-18s %-18s %-18s %-18s %-8s %-6s\n",
        "Dept","Hosts","Network","Broadcast","Gateway","Subnet Mask","Usable","/CIDR");
    printf("-------------------------------------------------------------------------------------------------------------\n");

    char buf1[32],buf2[32],buf3[32],buf4[32];
    for(int i=0;i<n;i++) {
        uint_to_ip(arr[i].network, buf1);
        uint_to_ip(arr[i].broadcast, buf2);
        uint_to_ip(arr[i].gateway, buf3);
        uint_to_ip(arr[i].subnetmask, buf4);

        printf("%-12s %-6u %-18s %-18s %-18s %-18s %-8u /%d\n",
            arr[i].name, arr[i].hosts, buf1, buf2, buf3, buf4, arr[i].usable, arr[i].prefix);
    }

    return 0;
}
