# quickFit
Tool for quickly fitting a data in a RooWorkspace

## Installation
```
source setup.sh
make
```

## Fitting your workspace
Simple fit with MIGRAD
```
quickFit -f filename.root -d dataset -p mu_ggH=1_-5_5,mu_VBF=1_-5_5
```

Fitting `mu_ggH` but fixing `mu_VBF=2`
```
quickFit -f filename.root -d dataset -p mu_ggH=1_-5_5,mu_VBF=2
```

Fixing all systematics with `ATLAS_*` prefix
```
quickFit -f filename.root -d dataset -p mu_ggH=1_-5_5,mu_VBF=1_-5_5 -n ATLAS_*
```

Including HESSE + MINOS fits
```
quickFit -f filename.root -d dataset -p mu_ggH=1_-5_5,mu_VBF=1_-5_5 --hesse 1 --minos 1
```

Outputting fit results to `output.root`
```
quickFit -f filename.root -d dataset -p mu_ggH=1_-5_5,mu_VBF=1_-5_5 -o output.root
```

# quickAsimov
Tool for creating Asimov dataset in input workspace

## How to use it

Prepare an XML file looks like the follwoing

```
<!DOCTYPE Asimov  SYSTEM 'asimovUtil.dtd'>  
<Asimov InputFile="my_fancy_input_workspace.root" OutputFile="my_fancier_output_workspace.root" >
  <Action Name="Asimov_data_name" Setup="mu=1,..." Action="fit:savesnapshot:genasimov..." SnapshotNuis="conditionalNuis_1" SnapshotGlob="conditionalGlobs_1"/>
  ...
</Asimov>
```
In the first line we provide the input and output path of the workspace we are trying to edit. If you would like to re-define the POI list, you can also list the POIs after the "POI"

The first attribute *"Name"* provides a name for the Asimov dataset if it is to be created (otherwise it does not affect anything in the workspace and is only used for bookkeeping). The second attribute *"Setup"* introduces initial configurations for any parameters in the model (not just POIs). The syntax is exactly the same as for the "-p" option of quickFit.
The third

| *Keyword* |*Meaning*|
| *fit* | Performing a maximum likelihood fit |
| *reset* | Reset all parameters to the states (initial values, ranges, and whether it is floating) before any actions in the current list are taken |
| *raw* | Reset all parameters to the states before any actions (including those in previous lines) are taken |
| *fixsyst* | Fix all the NPs corresponding to constraint pdfs (e.g. NPs for systematic uncertainties) to current values. Unconstrained NPs are not affected |
| *float* | Float all the NPs that have been fixed either in "Setup" or by "fixsyst" keyword. POIs that have been fixed are not affected |
| *genasimov* | Generating Asimov dataset using the name provided with "Name" attribute. *N.B. this keyword can only appear once in each action list* |
| *matchglob* | Matching the global observable values to the corresponding NP ones. *N.B. this keyword should always be accompanied by "reset" at the end of action list* |
| *savesnapshot* | Saving a snapshot, with names provided by the "SnapshotNuis" (for nuisance parameters), "SnapshotGlob" (for global observables), "SnapshotPOI" (for POIs), and/or "SnapshotAll" (for POIs, NPs, and global observables) attributes. *N.B. this keyword can only appear once in each action list* |
| *(snapshot name)* | Load the snapshot with given name |
