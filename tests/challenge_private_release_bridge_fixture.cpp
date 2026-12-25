#include "ChallengeShrinePrivatePreview.h"
#include "ChallengeBuilderManifest.h"
#include <iostream>
using namespace NaxxChallenge;
using namespace NaxxChallenge::ShrineSelection;
int main(int argc,char** argv)
{
    if(argc!=2) return 2;
    std::string_view mode(argv[1]);
    if(mode!="base" && mode!="candidate" && mode!="image" && mode!="base-image") return 2;
    auto catalogue=PrivateCatalogue((mode=="base"||mode=="base-image")?42:43,767,"1,512,513",true,
        "10,11/10/12/8/6/8/8,9");
    if(!catalogue) return 3;
    RuleSnapshot hc{SETTING_HARDCORE,FindRule(SETTING_HARDCORE)->handlerVersion,{}};
    hc.parameters.items[60]=123; // synthetic fixture, never live reward
    auto legacy=RunSnapshot::Create({hc});
    if(!legacy) return 3;
    PrivateCatalogueImage image{*catalogue,{}};
    image.templates.push_back(*legacy);
    for(auto mask:{512u,513u})
    {
        Builder::Selection choice{catalogue->version,mask,CostOfLiving::ApprovedPreset.quarters};
        auto snapshot=WithPrivatePricing(choice,*catalogue,mask==513u?legacy:std::nullopt);
        if(!snapshot) return 3;
        image.templates.push_back(std::move(*snapshot));
    }
    auto bytes=PrivateImageBytes(image);
    if(!bytes) return 3;
    if(mode=="image"||mode=="base-image")
    {
        std::cout.write(bytes->data(),static_cast<std::streamsize>(bytes->size()));
        return std::cout?0:1;
    }
    return Builder::Manifest::ExportDevelopment(std::cout,image.catalogue)?0:1;
}
