using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Text.Json;

if (args.Length < 2)
{
    Console.Error.WriteLine("Usage: WinmdDumper <path-to-Windows.winmd> <NamespacePrefix>");
    return 1;
}

string winmdPath = args[0];
string targetNs = args[1];

using var fs = File.OpenRead(winmdPath);
using var peReader = new PEReader(fs);
var reader = peReader.GetMetadataReader();

var typesOut = new List<object>();

foreach (var handle in reader.TypeDefinitions)
{
    var typeDef = reader.GetTypeDefinition(handle);
    string ns = reader.GetString(typeDef.Namespace);
    string name = reader.GetString(typeDef.Name);

    if (!ns.StartsWith(targetNs, StringComparison.Ordinal) || name.StartsWith("<"))
        continue;

    string? guid = ExtractGuid(reader, typeDef.GetCustomAttributes());
    string kind = ClassifyType(reader, typeDef);

    var methods = new List<object>();
    int slot = 6; // Slots 0..5 are IUnknown (3) + IInspectable (3)
    foreach (var mHandle in typeDef.GetMethods())
    {
        var mDef = reader.GetMethodDefinition(mHandle);
        string mName = reader.GetString(mDef.Name);
        var sig = mDef.DecodeSignature(new SimpleTypeProvider(), genericContext: null);

        var parameters = new List<object>();
        var paramHandles = mDef.GetParameters().ToList();
        for (int i = 0; i < sig.ParameterTypes.Length; i++)
        {
            var pHandle = paramHandles.FirstOrDefault(ph => reader.GetParameter(ph).SequenceNumber == i + 1);
            string pName = pHandle.IsNil ? $"arg{i}" : reader.GetString(reader.GetParameter(pHandle).Name);
            bool isOut = !pHandle.IsNil && (reader.GetParameter(pHandle).Attributes & ParameterAttributes.Out) != 0;
            parameters.Add(new { name = pName, type = sig.ParameterTypes[i], is_out = isOut });
        }

        methods.Add(new
        {
            name = mName,
            vtable_slot = slot++,
            is_special = (mDef.Attributes & MethodAttributes.SpecialName) != 0,
            return_type = sig.ReturnType,
            parameters
        });
    }

    typesOut.Add(new { ns, name, kind, guid, methods });
}

var json = JsonSerializer.Serialize(new { types = typesOut }, new JsonSerializerOptions { WriteIndented = true });
Console.WriteLine(json);
return 0;

static string ClassifyType(MetadataReader reader, TypeDefinition td)
{
    if ((td.Attributes & TypeAttributes.Interface) != 0) return "interface";
    if (td.BaseType.IsNil) return "class";
    string baseName = td.BaseType.Kind switch
    {
        HandleKind.TypeReference => reader.GetString(reader.GetTypeReference((TypeReferenceHandle)td.BaseType).Name),
        HandleKind.TypeDefinition => reader.GetString(reader.GetTypeDefinition((TypeDefinitionHandle)td.BaseType).Name),
        _ => ""
    };
    return baseName switch
    {
        "Enum" => "enum",
        "ValueType" => "struct",
        "MulticastDelegate" => "delegate",
        _ => "class"
    };
}

static string? ExtractGuid(MetadataReader reader, CustomAttributeHandleCollection attrs)
{
    foreach (var ah in attrs)
    {
        var attr = reader.GetCustomAttribute(ah);
        if (attr.Constructor.Kind != HandleKind.MemberReference) continue;
        var mr = reader.GetMemberReference((MemberReferenceHandle)attr.Constructor);
        if (mr.Parent.Kind != HandleKind.TypeReference) continue;
        var tr = reader.GetTypeReference((TypeReferenceHandle)mr.Parent);
        if (reader.GetString(tr.Name) == "GuidAttribute")
        {
            var blob = reader.GetBlobReader(attr.Value);
            blob.ReadUInt16(); // prolog 0x0001
            uint a = blob.ReadUInt32();
            ushort b = blob.ReadUInt16();
            ushort c = blob.ReadUInt16();
            byte[] d = blob.ReadBytes(8);
            return $"{{{a:X8}-{b:X4}-{c:X4}-{d[0]:X2}{d[1]:X2}-{d[2]:X2}{d[3]:X2}{d[4]:X2}{d[5]:X2}{d[6]:X2}{d[7]:X2}}}";
        }
    }
    return null;
}

class SimpleTypeProvider : ISignatureTypeProvider<string, object?>
{
    public string GetPrimitiveType(PrimitiveTypeCode typeCode) => typeCode.ToString();
    public string GetTypeFromDefinition(MetadataReader reader, TypeDefinitionHandle handle, byte rawTypeKind)
    {
        var td = reader.GetTypeDefinition(handle);
        return $"{reader.GetString(td.Namespace)}.{reader.GetString(td.Name)}";
    }
    public string GetTypeFromReference(MetadataReader reader, TypeReferenceHandle handle, byte rawTypeKind)
    {
        var tr = reader.GetTypeReference(handle);
        return $"{reader.GetString(tr.Namespace)}.{reader.GetString(tr.Name)}";
    }
    public string GetSZArrayType(string elementType) => $"{elementType}[]";
    public string GetByReferenceType(string elementType) => $"{elementType}&";
    public string GetPointerType(string elementType) => $"{elementType}*";
    public string GetGenericInstantiation(string genericType, System.Collections.Immutable.ImmutableArray<string> typeArguments)
        => $"{genericType}<{string.Join(",", typeArguments)}>";
    public string GetArrayType(string elementType, ArrayShape shape) => $"{elementType}[]";
    public string GetFunctionPointerType(MethodSignature<string> signature) => "fnptr";
    public string GetGenericMethodParameter(object? genericContext, int index) => $"!!{index}";
    public string GetGenericTypeParameter(object? genericContext, int index) => $"!{index}";
    public string GetModifiedType(string modifier, string unmodifiedType, bool isRequired) => unmodifiedType;
    public string GetPinnedType(string elementType) => elementType;
    public string GetTypeFromSpecification(MetadataReader reader, object? genericContext, TypeSpecificationHandle handle, byte rawTypeKind) => "spec";
}
