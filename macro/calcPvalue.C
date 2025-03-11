void calcPvalue(TString hatFileName, TString fixFileName, int ndof, TString outputFile, bool oneSided = true){
  TChain *cMuHat=new TChain("nllscan");
  cMuHat->Add(hatFileName);
  TChain *cMuFix=new TChain("nllscan");
  cMuFix->Add(fixFileName);

  double nllMuHat, nllMuFix;
  cMuHat->SetBranchAddress("nll",&nllMuHat);
  cMuHat->GetEntry(0);
  cMuFix->SetBranchAddress("nll",&nllMuFix);
  cMuFix->GetEntry(0);

  double dnll=2*(nllMuFix-nllMuHat);
  // cout<<dnll<<endl;
  double pvalue =  ROOT::Math::chisquared_cdf_c(dnll,ndof);
  // cout<<pvalue<<endl;
  if(ndof==1 && oneSided) pvalue=1-ROOT::Math::normal_cdf(sqrt(dnll),1,0);
  ofstream fout(outputFile);
  cout<<"Pvalue for same mu case:"<<pvalue<<", significance "<<RooStats::PValueToSignificance(pvalue)<<", DNLL="<<dnll<<endl;
  fout<<"Pvalue for same mu case:"<<pvalue<<", significance "<<RooStats::PValueToSignificance(pvalue)<<", DNLL="<<dnll<<endl;
  fout.close();
}
