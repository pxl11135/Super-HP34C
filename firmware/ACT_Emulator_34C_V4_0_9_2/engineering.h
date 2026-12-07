#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
struct RChoice { double a,b,c,value,error; int type,n; };
static const int e24[]={10,11,12,13,15,16,18,20,22,24,27,30,33,36,39,43,47,51,56,62,68,75,82,91};
static RChoice bestR[10]; static int countR=0;
static double targetR=0;
static double parallelR(double a,double b){return a*b/(a+b);}
static void offerR(double a,double b,double c,int type,int n,double v){
 double e=fabs(v-targetR)/targetR; int i=0;
 while(i<countR && (bestR[i].error<e-1e-14 || (fabs(bestR[i].error-e)<=1e-14 && bestR[i].n<=n)))i++;
 if(i>=10)return; if(countR<10)countR++; for(int j=countR-1;j>i;j--)bestR[j]=bestR[j-1]; bestR[i]={a,b,c,v,e,type,n};
}
// Each topology is monotone in c. Merge the two sides of its inverse
// by actual output error; at most 10 candidates per fixed pair suffice.
static double evalR(double a,double b,double c,int type){double p=parallelR(a,b);switch(type){case 3:return a+b+c;case 4:return parallelR(p,c);case 5:return p+c;default:return parallelR(a+b,c);}}
static void searchR(double t){targetR=t;countR=0;double r[169];int n=0;double decade=0.1;for(int d=0;d<7;d++,decade*=10)for(int k:e24)r[n++]=k*decade;r[n++]=1e7;
 for(int i=0;i<n;i++){double a=r[i];offerR(a,0,0,0,1,a);for(int j=i;j<n;j++){double b=r[j],p=parallelR(a,b);offerR(a,b,0,1,2,a+b);offerR(a,b,0,2,2,p);
 for(int type=3;type<=6;type++){int first=type<=4?j:0;double base=type==3?a+b:type==4?p:type==5?p:a+b;double ideal=(type==3||type==5)?t-base:(t>=base?1e100:t*base/(base-t));int lo=first,hi=n;while(lo<hi){int mid=(lo+hi)/2;if(r[mid]<ideal)lo=mid+1;else hi=mid;}int l=lo-1,h=lo;
 for(int k=0;k<10&&(l>=first||h<n);k++){double vl=l>=first?evalR(a,b,r[l],type):0, vh=h<n?evalR(a,b,r[h],type):0;double el=l>=first?fabs(vl-t):1e100,eh=h<n?fabs(vh-t):1e100;bool left=el<=eh;double v=left?vl:vh;int idx=left?l--:h++;if(countR==10&&fabs(v-t)/t>bestR[9].error+1e-14)break;offerR(a,b,r[idx],type,3,v);}
 }}}
}
static void fmtR(double r,char *b){if(r>=1e6)snprintf(b,16,"%.6gM",r/1e6);else if(r>=1e3)snprintf(b,16,"%.6gk",r/1e3);else snprintf(b,16,"%.6gR",r);}
static void exprR(const RChoice &r,char *out,size_t len){char a[16],b[16],c[16];fmtR(r.a,a);fmtR(r.b,b);fmtR(r.c,c);switch(r.type){case 0:snprintf(out,len,"%s",a);break;case 1:snprintf(out,len,"%s+%s",a,b);break;case 2:snprintf(out,len,"%s||%s",a,b);break;case 3:snprintf(out,len,"%s+%s+%s",a,b,c);break;case 4:snprintf(out,len,"%s||%s||%s",a,b,c);break;case 5:snprintf(out,len,"(%s||%s)+%s",a,b,c);break;case 6:snprintf(out,len,"(%s+%s)||%s",a,b,c);break;}}
