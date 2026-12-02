/****************************************************************************
** Copyright 2019 The Open Group
** Copyright 2019 Bluware, Inc.
**
** Licensed under the Apache License, Version 2.0 (the "License");
** you may not use this file except in compliance with the License.
** You may obtain a copy of the License at
**
**     http://www.apache.org/licenses/LICENSE-2.0
**
** Unless required by applicable law or agreed to in writing, software
** distributed under the License is distributed on an "AS IS" BASIS,
** WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
** See the License for the specific language governing permissions and
** limitations under the License.
****************************************************************************/

#include <BulkDataStore/VDSObjectParser.h>

#include <json/json.h>

#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

// A VDSObject stores the discrete flag under a different key for the primary
// channel (DiscreteData) than for the secondary channels (Discrete). The
// fixture below sets the two keys independently, through the placeholders
// @PRIMARY_DISCRETE@ and @SECONDARY_DISCRETE@, so that reading either channel
// kind through the wrong key is visible in the translated layout.
static const char vdsObjectTemplate[] =
R"vds(CreateObj("HueVDSSubset", "", 1)
{
VoxelFormat="HUEVOXELFORMAT_R32";
VoxelComponents="HUEVOXELCOMPONENTS_1";
DiscreteData="@PRIMARY_DISCRETE@";
ValueName="Amplitude";
ValueUnit="unitless";
ValueRange:
{
  Min=-1;
  Max=1;
}
IntegerScale=1;
IntegerOffset=0;
UseNoValue="FALSE";
NoValue=0;
FullVCSize="HUEVCSIZE_128";
NegativeMargin=0;
PositiveMargin=0;
LODLevels="LODLevel0";
Create2DLODs="FALSE";
ForceFullResolutionDimension="FALSE";
FullResolutionDimension=-1;
Dimensions="HUEDIMENSION_3";
Dimension0Name="Sample";
Dimension0Unit="ms";
Dimension0Size=100;
Dimension0Coordinate:
{
  Min=0;
  Max=99;
}
Dimension1Name="Crossline";
Dimension1Unit="unitless";
Dimension1Size=100;
Dimension1Coordinate:
{
  Min=0;
  Max=99;
}
Dimension2Name="Inline";
Dimension2Unit="unitless";
Dimension2Size=100;
Dimension2Coordinate:
{
  Min=0;
  Max=99;
}
VolumeDataChannelDescriptor:
{
  1,
  {
    Format="HUEVOXELFORMAT_U8";
    Components="HUEVOXELCOMPONENTS_1";
    Name="Facies";
    Unit="";
    ValueRange:
    {
      Min=0;
      Max=255;
    }
    IntegerScale=1;
    IntegerOffset=0;
    UseNoValue="FALSE";
    NoValue=0;
    Discrete="@SECONDARY_DISCRETE@";
    Renderable="TRUE";
    AllowLossyCompression="FALSE";
    UseZipForLosslessCompression="FALSE";
    ChannelMapping=1976800267773298824;
    MappedValues=1;
  }
}
}
)vds";

static void Replace(std::string &target, std::string const &placeholder, std::string const &value)
{
  size_t position = target.find(placeholder);
  ASSERT_NE(position, std::string::npos);
  target.replace(position, placeholder.size(), value);
}

static std::string MakeVDSObject(std::string const &primaryDiscreteData, std::string const &secondaryDiscrete)
{
  std::string vdsObject(vdsObjectTemplate);

  Replace(vdsObject, "@PRIMARY_DISCRETE@", primaryDiscreteData);
  Replace(vdsObject, "@SECONDARY_DISCRETE@", secondaryDiscrete);

  return vdsObject;
}

// Runs a serialized VDSObject through the same parser entry points that
// VolumeDataStoreVDSFile::ParseVDSObject uses and returns the translated layout.
static Json::Value TranslateVDSObject(std::string const &vdsObject)
{
  Parser *parser = nullptr;

  EXPECT_TRUE(InitializeParser(nullptr, &parser, vdsObject.c_str()));
  EXPECT_TRUE(ParseVDS(&parser));

  size_t size = GetVolumeDataLayoutJsonString(parser, nullptr, 0);
  std::vector<char> jsonString(size, 0);
  GetVolumeDataLayoutJsonString(parser, jsonString.data(), jsonString.size());

  DeInitializeParser(&parser);

  Json::Value root;
  Json::CharReaderBuilder rbuilder;
  rbuilder["collectComments"] = false;
  std::unique_ptr<Json::CharReader> reader(rbuilder.newCharReader());

  std::string errors;
  EXPECT_TRUE(reader->parse(jsonString.data(), jsonString.data() + jsonString.size(), &root, &errors)) << errors;

  return root;
}

GTEST_TEST(ParseVDSObject, DiscreteSecondaryChannel)
{
  Json::Value channelDescriptors = TranslateVDSObject(MakeVDSObject("FALSE", "TRUE"))["channelDescriptors"];

  ASSERT_EQ(channelDescriptors.size(), 2u);
  EXPECT_FALSE(channelDescriptors[0]["discrete"].asBool());
  EXPECT_TRUE(channelDescriptors[1]["discrete"].asBool());
}

GTEST_TEST(ParseVDSObject, DiscretePrimaryChannel)
{
  Json::Value channelDescriptors = TranslateVDSObject(MakeVDSObject("TRUE", "FALSE"))["channelDescriptors"];

  ASSERT_EQ(channelDescriptors.size(), 2u);
  EXPECT_TRUE(channelDescriptors[0]["discrete"].asBool());
  EXPECT_FALSE(channelDescriptors[1]["discrete"].asBool());
}
