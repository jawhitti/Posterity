<%@ WebHandler Language="C#" Class="ImageHandler" %>
using System;
using System.IO;
using System.Web;
using System.Storage;
using WinFSFile = System.Storage.Files.File;

public class ImageHandler : IHttpHandler
{
    public bool IsReusable { get { return true; } }

    public void ProcessRequest(HttpContext context)
    {
        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            Folder home = Folder.GetRootFolder(ic).GetOneMemberWithName("LongblogWeb") as Folder;
            string name = context.Request.QueryString["image"];
            WinFSFile image = home.GetOneMemberWithName(name) as WinFSFile;
            context.Response.ContentType = Path.GetExtension(name).ToLower() == ".png" ? "image/png" : "image/jpeg";
            context.Response.OutputStream.Write(image.Stream, 0, image.Stream.Length);
        }
    }
}
